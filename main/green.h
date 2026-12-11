// green.h
#ifndef _GREEN_H_
#define _GREEN_H_

namespace GreenConfig {
    // 当SPEAK_COUNT大于等于SPEAK_COUNT_STOP时设置设备状态为空闲
    constexpr int SPEAK_COUNT = 0;
    constexpr const int SPEAK_COUNT_STOP = 3;
    // 第一次对话是否先查询所有设备
    constexpr bool QUERY_FLAG = false;
    // 查询所有设备提示语
    constexpr const char* QUERY_PROMPT = "，你先回答在不在，再帮我查询所有设备（调用GetLiveContext），不用回答查询过程与结果。";

    // MQTT配置
    constexpr const char* MQTT_SERVER_IP = "192.168.1.11";
    constexpr int MQTT_SERVER_PORT = 1883;
    constexpr const char* MQTT_CLIENT_ID = "green_esp32s3_mqtt";
    constexpr const char* MQTT_TOPIC = "green/text/yx/xayxzx/command";
    // 小爱音箱回复
    constexpr const char* MQTT_TOPIC_XATXHF = "green/text/yx/xayxhf/state";
    // 防止频繁重连
    constexpr int MQTT_RECONNECT_DELAY_MS = 5000;

    // TTS 3.0 配置
    // TODO TTS API_KEY
    constexpr const char* API_KEY = "todo";
    // 句尾静音时长，范围 0~30000ms（静音仅追加在整段文本的最后一句末尾）
    constexpr int SILENCE = 0;
    // 音量倍率，取值范围 [0.5, 2.0]，默认 1.0（原 2.0 loudness_rate=50 对应 1.5 倍音量）
    constexpr double VOLUME = 1.5;
    // 豆包语音合成大模型 3.0 模型 ID
    constexpr const char* MODEL_ID = "doubao-seed-tts-3.0";
    // 3.0 音色 ID（仅支持语音合成大模型 3.0 音色，不支持 1.0/2.0 音色，请替换为控制台已开通的 3.0 音色）
    constexpr const char* VOICE_ID = "multi_female_tuanzi_v3_uranus_bigtts";
}

#endif // _GREEN_H_
    // 第一次对话是否先查询所有设备
    constexpr bool QUERY_FLAG = false;
    // 查询所有设备提示语
    constexpr const char* QUERY_PROMPT = "，你先回答在不在，再帮我查询所有设备（调用GetLiveContext），不用回答查询过程与结果。";

    // MQTT配置
    constexpr const char* MQTT_SERVER_IP = "192.168.1.11";
    constexpr int MQTT_SERVER_PORT = 1883;
    constexpr const char* MQTT_CLIENT_ID = "green_esp32s3_mqtt";
    constexpr const char* MQTT_TOPIC = "green/text/yx/xayxzx/command";
    // 小爱音箱回复
    constexpr const char* MQTT_TOPIC_XATXHF = "green/text/yx/xayxhf/state";
    // 防止频繁重连
    constexpr int MQTT_RECONNECT_DELAY_MS = 5000;

    // TTS配置
    // TODO TTS API_KEY
    constexpr const char* API_KEY = "todo";
    // 设置该参数可在句尾增加静音时长，范围0~30000ms。（注：增加的句尾静音主要针对传入文本最后的句尾，而非每句话的句尾）
    constexpr const char* SILENCE = "0";
    // 音量，取值范围[-50,100]，100代表2.0倍音量，-50代表0.5倍音量（mix音色暂不支持）
    constexpr const char* LOUDNESS = "50";
    // 豆包语音合成大模型，seed-tts-2.0：对应计费商品为 “语音合成2.0字符版”；seed-tts-1.0：对应计费商品为“语音合成1.0字符版”
    constexpr const char* RESOURCE_ID = "seed-tts-2.0";
    // 发音人，1.0(zh_female_kefunvsheng_mars_bigtts)、2.0(zh_female_vv_uranus_bigtts)
    constexpr const char* SPEAKER = "zh_female_vv_uranus_bigtts";
}

#endif // _GREEN_H_
