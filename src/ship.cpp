#ifdef SHIP_STATION
#include <Arduino.h>
#include <U8g2lib.h>
#include "radio/lora.h"

// Heltec WiFi LoRa 32 V3 integrated OLED, separate from external sensors.
static U8G2_SSD1306_128X64_NONAME_F_SW_I2C screen(U8G2_R0, 18, 17, 21);
static const char* label(State s) {
    switch(s) {
        case State::DRY: return "DRY";
        case State::WET_SAFE: return "WATER";
        case State::WET_DANGER: return "DANGER";
        case State::MANUAL_ALARM: return "SOS";
    }
    return "UNKNOWN";
}
void setup() {
    Serial.begin(115200);
    pinMode(36, OUTPUT); digitalWrite(36, LOW);
    delay(100);
    screen.begin(); screen.setFont(u8g2_font_6x10_tf);
    Serial.println("SHIP STATION: receive only");
    lora_init();
}
void loop() {
    lora_update(State::DRY);
    static uint32_t lastFrame=0, lastLog=0;
    uint32_t now=millis();
    if(now-lastFrame<250) { delay(5); return; }
    lastFrame=now;
    int count=0;
    const PeerInfo* peers=lora_get_peers(count);
    int order[MAX_PEERS], n=0;
    // Online alarms first, then other online nodes, then offline history.
    for(int group=0;group<3;++group) for(int i=0;i<count;++i) {
        bool online=now-peers[i].last_seen_ms<PEER_TIMEOUT_MS;
        int category=!online?2:peers[i].alarm?0:1;
        if(category==group) order[n++]=i;
    }
    int pages=max(1,(n+3)/4), page=(now/4000)%pages;
    screen.clearBuffer();
    char line[40];
    snprintf(line,sizeof(line),"SHIP %d/%d  %d/%d",lora_status().peers_online,count,page+1,pages);
    screen.drawStr(0,10,line);
    screen.drawStr(0,21,!lora_status().ready?"RADIO ERROR":lora_status().any_alarm?"!! REMOTE ALARM !!":lora_status().peers_online?"BRACELETS ONLINE":"NO LINK / WAITING");
    if(!n) screen.drawStr(0,38,"Waiting for packets");
    for(int row=0;row<4 && page*4+row<n;++row) {
        const auto &p=peers[order[page*4+row]];
        bool online=now-p.last_seen_ms<PEER_TIMEOUT_MS;
        snprintf(line,sizeof(line),"%08lX %s%s",(unsigned long)p.id,
                 online?label(p.state):"LOST",p.alarm?"!":"");
        screen.drawStr(0,32+row*10,line);
    }
    screen.sendBuffer();
    if(now-lastLog>=2000) {
        lastLog=now;
        Serial.printf("SHIP online=%d known=%d alarm=%d\n",lora_status().peers_online,count,lora_status().any_alarm);
        for(int i=0;i<count;++i) Serial.printf("ID=%08lX %s last_state=%s last_alarm=%d age_ms=%lu\n",
            (unsigned long)peers[i].id,now-peers[i].last_seen_ms<PEER_TIMEOUT_MS?"ONLINE":"LOST",
            label(peers[i].state),peers[i].alarm,(unsigned long)(now-peers[i].last_seen_ms));
    }
}
#endif
