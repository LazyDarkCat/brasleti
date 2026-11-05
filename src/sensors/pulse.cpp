#include "pulse.h"
#include "config.h"
#include <Arduino.h>
#include <Wire.h>
#include <MAX30105.h>
#include <heartRate.h>

namespace {
constexpr uint8_t ADDRESS = 0x57;
constexpr uint8_t FIFO_POINTERS = 0x04;
constexpr uint8_t FIFO_DATA = 0x07;
// 400 conversions/s, averaged in groups of four: 100 FIFO samples/s.
constexpr uint32_t SAMPLE_MS = 10;
constexpr uint32_t MAX_POLL_GAP_MS = 250; // Hardware FIFO holds 32 samples.
constexpr uint32_t BEAT_TIMEOUT_MS = 2500;
constexpr uint16_t WARMUP_SAMPLES = 200;
// Starting values only: calibrate with the actual mounting and LED current.
constexpr int32_t CONTACT_ON = 50000;
constexpr int32_t CONTACT_OFF = 40000;
constexpr int32_t SATURATION = 260000;

MAX30105 sensor;
PulseData result = {};
bool initialized = false;
uint32_t lastPoll = 0;
uint32_t lastSample = 0;
uint32_t sampleTime = 0;
uint32_t lastBeat = 0;
bool haveBeat = false;
uint16_t warmup = 0;
uint16_t intervals[4] = {};
uint8_t intervalCount = 0;
uint8_t intervalIndex = 0;
uint32_t samplesRead = 0;
uint32_t busErrors = 0;
uint32_t overflows = 0;
uint32_t pollGaps = 0;
uint32_t maxGap = 0;
uint32_t lastDiagnostic = 0;
const char *readState = "STARTING";

bool readBytes(uint8_t reg, uint8_t *data, uint8_t count) {
    Wire1.beginTransmission(ADDRESS);
    Wire1.write(reg);
    if (Wire1.endTransmission(false) != 0) return false;
    if (Wire1.requestFrom(ADDRESS, count) != count) {
        while (Wire1.available()) Wire1.read();
        return false;
    }
    for (uint8_t i = 0; i < count; ++i) data[i] = Wire1.read();
    return true;
}

bool writeByte(uint8_t reg, uint8_t value) {
    Wire1.beginTransmission(ADDRESS);
    Wire1.write(reg);
    Wire1.write(value);
    const bool ok = Wire1.endTransmission() == 0;
    if (!ok) ++busErrors;
    return ok;
}

bool readPointers(uint8_t *pointers) {
    // Address each control register explicitly, as in the SparkFun driver.
    return readBytes(0x04, &pointers[0], 1) &&
           readBytes(0x05, &pointers[1], 1) &&
           readBytes(0x06, &pointers[2], 1);
}

bool clearFifo() {
    // Pause conversions so the reset and its readback cannot race a new sample.
    if (!writeByte(0x09, 0x83)) return false;
    bool ok = writeByte(0x04, 0);
    ok = writeByte(0x05, 0) && ok;
    ok = writeByte(0x06, 0) && ok;
    uint8_t pointers[3] = {};
    const bool readOk = readPointers(pointers);
    if (!readOk) ++busErrors;
    ok = ok && readOk && pointers[0] == 0 &&
         pointers[1] == 0 && pointers[2] == 0;
    // Always attempt to resume, including after a failed reset/readback.
    const bool resumed = writeByte(0x09, 0x03);
    if (!ok || !resumed) readState = "FIFO_RESET_FAILED";
    return ok && resumed;
}

PulseData reportResult() {
    const uint32_t now = millis();
    if (now - lastDiagnostic >= 5000) {
        lastDiagnostic = now;
        // Distinguish real zero-valued samples from values cleared on error.
        uint8_t mode = 0, pointers[3] = {};
        const bool registersOk = readBytes(0x09, &mode, 1) &&
            readPointers(pointers);
        if (!registersOk) ++busErrors;
        Serial.printf("PULSE_DIAG state=%s samples=%lu i2c_errors=%lu "
                      "overflows=%lu gaps=%lu max_gap_ms=%lu age_ms=%lu "
                      "regs=%s mode=0x%02X wr=%u rd=%u ovf=%u\n",
            readState, (unsigned long)samplesRead, (unsigned long)busErrors,
            (unsigned long)overflows, (unsigned long)pollGaps,
            (unsigned long)maxGap, (unsigned long)(now - lastSample),
            registersOk ? "OK" : "ERROR", mode,
            pointers[0], pointers[2], pointers[1]);
        maxGap = 0;
    }
    return result;
}

void resetEstimate() {
    result.bpm = 0;
    haveBeat = false;
    warmup = 0;
    intervalCount = 0;
    intervalIndex = 0;
}

void invalidate() {
    result = {};
    resetEstimate();
}

void processSample(int32_t red, int32_t ir) {
    result.red = red;
    result.ir = ir;
    sampleTime += SAMPLE_MS;

    const bool contact = ir >= (result.finger ? CONTACT_OFF : CONTACT_ON);
    if (contact != result.finger) resetEstimate();
    result.finger = contact;

    // SparkFun's beat detector internally takes a 16-bit input. Scale the
    // 18-bit ADC data to avoid truncation at 65536 and false zero crossings.
    // Feed continuously; after contact/errors, allow its filters to settle.
    const bool beat = checkForBeat(ir >> 2);
    if (!contact || ir >= SATURATION || red >= SATURATION) {
        resetEstimate();
        return;
    }
    if (warmup < WARMUP_SAMPLES) {
        ++warmup;
        return;
    }

    if (haveBeat && sampleTime - lastBeat > BEAT_TIMEOUT_MS) {
        result.bpm = 0;
        haveBeat = false;
        intervalCount = 0;
        intervalIndex = 0;
    }
    if (!beat) return;
    if (!haveBeat) {
        lastBeat = sampleTime;
        haveBeat = true;
        return;
    }

    const uint32_t interval = sampleTime - lastBeat;
    // Broad algorithm limits (~30..220 BPM), not clinical alarm thresholds.
    if (interval < 270) return; // Ignore a second edge of the same beat.
    lastBeat = sampleTime;
    if (interval > 2000) {
        result.bpm = 0;
        intervalCount = 0;
        intervalIndex = 0;
        return;
    }
    intervals[intervalIndex] = static_cast<uint16_t>(interval);
    intervalIndex = (intervalIndex + 1) % 4;
    if (intervalCount < 4) ++intervalCount;
    // Do not publish an estimate from a single isolated pair of edges.
    if (intervalCount < 3) return;
    uint32_t total = 0;
    for (uint8_t i = 0; i < intervalCount; ++i) total += intervals[i];
    result.bpm = (60000UL * intervalCount + total / 2) / total;
}
} // namespace

bool pulse_init() {
    initialized = false;
    invalidate();
    sampleTime = 0;
    samplesRead = busErrors = overflows = pollGaps = maxGap = 0;
    lastDiagnostic = millis();
    readState = "STARTING";
    // Share the existing BNO055 bus; do not use the display's Wire bus.
    Wire1.begin(I2C_SDA, I2C_SCL);
    if (!sensor.begin(Wire1, 100000, ADDRESS)) return false;
    sensor.setup(0x1F, 4, 2, 400, 411, 4096); // Red + IR, no green LED.
    sensor.disableFIFORollover();
    uint8_t mode = 0;
    if (!readBytes(0x09, &mode, 1) || mode != 0x03 || !clearFifo()) {
        return false;
    }
    lastPoll = lastSample = millis();
    initialized = true;
    return true;
}

PulseData pulse_read() {
    // Call pulse_init() in setup(), then pulse_read() each loop (10-20 ms).
    // The caller owns measurement output; this module logs diagnostics at 1 Hz.
    // bpm == 0 means "no estimate", NOT absence of a heartbeat.
    if (!initialized) return {};
    const uint32_t now = millis();
    const uint32_t gap = now - lastPoll;
    if (gap > maxGap) maxGap = gap;
    if (now - lastPoll > MAX_POLL_GAP_MS) {
        ++pollGaps;
        readState = "POLL_GAP";
        invalidate();
        clearFifo(); // Never bridge missing samples when measuring intervals.
        lastPoll = now;
        return reportResult();
    }
    lastPoll = now;

    uint8_t pointers[3];
    if (!readPointers(pointers)) {
        ++busErrors;
        readState = "I2C_POINTER_ERROR";
        invalidate();
        clearFifo();
        return reportResult();
    }
    if (pointers[1]) {
        ++overflows;
        readState = "FIFO_OVERFLOW";
        invalidate();
        clearFifo();
        return reportResult();
    }
    const uint8_t count = (pointers[0] - pointers[2]) & 0x1F;
    // Read hardware FIFO directly: the library's four-slot software buffer
    // would drop samples when several arrive between calls (e.g. during radio).
    for (uint8_t i = 0; i < count; ++i) {
        uint8_t bytes[6];
        if (!readBytes(FIFO_DATA, bytes, sizeof(bytes))) {
            ++busErrors;
            readState = "I2C_SAMPLE_ERROR";
            invalidate();
            clearFifo();
            return reportResult();
        }
        const int32_t red = ((uint32_t(bytes[0]) << 16) |
                             (uint32_t(bytes[1]) << 8) | bytes[2]) & 0x3FFFF;
        const int32_t ir = ((uint32_t(bytes[3]) << 16) |
                            (uint32_t(bytes[4]) << 8) | bytes[5]) & 0x3FFFF;
        processSample(red, ir);
        ++samplesRead;
    }
    if (count) {
        lastSample = millis();
        readState = (result.ir == 0 && result.red == 0) ? "ZERO_SAMPLE" : "SAMPLES_OK";
    } else if (now - lastSample > MAX_POLL_GAP_MS) {
        readState = "NO_NEW_SAMPLES";
        invalidate();
    }
    return reportResult();
}
