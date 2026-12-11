#include "green_service.h"
#include <cstring>
#include <sstream>

#define TAG "GreenService"

// 只保留实现部分，不要重新定义类
GreenService& GreenService::Instance() {
    static GreenService instance;
    return instance;
}

bool GreenService::SetChatMessage(const std::string& message) {
    try {
        auto display = Board::GetInstance().GetDisplay();
        Application::GetInstance().Schedule([display, message]() {
            display->SetChatMessage("assistant", message.c_str());
        });
        return true;
    } catch (...) {
        return false;
    }
}

bool GreenService::SendTTSRequest(const std::string& text, std::string& response) {
    ESP_LOGI(TAG, "SendTTSRequest start, text len=%d", text.length());

    // 获取 Board 实例并创建 HTTP 客户端，同时关闭连接复用避免 ReadAll 等待 EOF
    auto& board = Board::GetInstance();
    auto http = board.GetNetwork()->CreateHttp(0);

    // 构造 TTS 3.0 URL 和 JSON 请求体
    std::string url = "https://voice.cn-beijing.volces.com/api/v3/text-to-speech/" +
                      std::string(GreenConfig::VOICE_ID) + "/streaming";

    cJSON* root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "text", text.c_str());
    cJSON_AddStringToObject(root, "model_id", GreenConfig::MODEL_ID);
    cJSON_AddStringToObject(root, "language_code", "auto");

    cJSON* output_format = cJSON_CreateObject();
    cJSON_AddStringToObject(output_format, "format", "ogg_opus");
    cJSON_AddNumberToObject(output_format, "sample_rate", 48000);
    cJSON_AddItemToObject(root, "output_format", output_format);

    cJSON* voice_settings = cJSON_CreateObject();
    cJSON_AddNumberToObject(voice_settings, "volume", GreenConfig::VOLUME);
    cJSON_AddItemToObject(root, "voice_settings", voice_settings);

    cJSON_AddBoolToObject(root, "enable_subtitle", false);
    cJSON_AddBoolToObject(root, "enable_markdown_filter", true);
    cJSON_AddNumberToObject(root, "silence_duration", GreenConfig::SILENCE);

    char* payload_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (payload_str == nullptr) {
        ESP_LOGE(TAG, "Failed to serialize TTS 3.0 JSON payload");
        return false;
    }
    std::string payload(payload_str);
    cJSON_free(payload_str);

    ESP_LOGI(TAG, "HTTP POST URL: %s", url.c_str());
    ESP_LOGI(TAG, "HTTP payload: %s", payload.c_str());
    // 关闭连接复用，避免 ReadAll 等待 EOF
    http->SetKeepAlive(false);
    // 设置请求头（TTS 3.0 不再需要 X-Api-Resource-Id）
    http->SetHeader("X-Api-Key", GreenConfig::API_KEY);
    http->SetHeader("Content-Type", "application/json");
    // 设置请求体
    http->SetContent(payload.c_str());
    // 打开连接并发送请求
    ESP_LOGI(TAG, "Opening HTTP connection...");
    if (!http->Open("POST", url)) {
        ESP_LOGE(TAG, "Failed to open HTTP connection");
        return false;
    }
    // 获取响应状态码
    int status_code = http->GetStatusCode();
    ESP_LOGI(TAG, "HTTP status code: %d", status_code);
    if (status_code != 200) {
        ESP_LOGE(TAG, "Unexpected status code %d", status_code);
        http->Close();
        return false;
    }
    // 读取响应数据
    std::string body;
    constexpr size_t kReadBufferSize = 512;
    std::vector<char> read_buffer(kReadBufferSize);

    while (true) {
        int len = http->Read(read_buffer.data(), read_buffer.size());
        if (len < 0) {
            ESP_LOGE(TAG, "Failed to read HTTP response");
            http->Close();
            return false;
        }
        if (len == 0) {
            break;
        }
        body.append(read_buffer.data(), len);
    }

    response = std::move(body);
    ESP_LOGI(TAG, "Response length: %d", response.length());
    http->Close();
    // 调试输出响应数据
    ESP_LOGI(TAG, "SendTTSRequest succeeded");
    return true;
}

std::vector<uint8_t> GreenService::DecodeBase64Audio(const std::string& base64Data) {
    // 计算解码后数据长度
    size_t output_len = 0;
    int ret = mbedtls_base64_decode(nullptr, 0, &output_len, 
                                  (const unsigned char*)base64Data.data(), base64Data.length());
    if (ret != MBEDTLS_ERR_BASE64_BUFFER_TOO_SMALL) {
        // 处理错误
        return {};
    }
    std::vector<uint8_t> decodedData(output_len);
    // 执行base64解码
    ret = mbedtls_base64_decode(decodedData.data(), decodedData.size(), &output_len,
                               (const unsigned char*)base64Data.data(), base64Data.length());
    if (ret != 0) {
        // 处理解码错误
        return {};
    }
    decodedData.resize(output_len);
    return decodedData;
}


std::vector<uint8_t> GreenService::ParseAudioData(const std::string& response) {
    // TTS 3.0 响应为 JSONL 格式，每行一个 JSON 事件对象
    std::istringstream stream(response);
    std::string line;
    std::vector<uint8_t> combinedAudioData; // 存储所有解码后的音频数据
    while (std::getline(stream, line)) {
        // 去除可能存在的 \r 并跳过空行
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) continue;

        cJSON* root = cJSON_Parse(line.c_str());
        if (root == nullptr) {
            ESP_LOGE(TAG, "Failed to parse JSON line: %s", line.c_str());
            return {};
        }

        // 检查 event 字段
        cJSON* eventItem = cJSON_GetObjectItem(root, "event");
        if (!eventItem || !cJSON_IsString(eventItem)) {
            ESP_LOGE(TAG, "Invalid or missing event field");
            cJSON_Delete(root);
            return {};
        }

        const char* event = eventItem->valuestring;
        if (std::strcmp(event, "audio") == 0) {
            cJSON* audioItem = cJSON_GetObjectItem(root, "audio");
            if (audioItem && cJSON_IsString(audioItem)) {
                std::string base64Data = audioItem->valuestring;
                auto decodedAudio = DecodeBase64Audio(base64Data);
                if (decodedAudio.empty()) {
                    ESP_LOGE(TAG, "Failed to decode audio data");
                } else {
                    combinedAudioData.insert(combinedAudioData.end(),
                                            decodedAudio.begin(), decodedAudio.end());
                }
            }
        } else if (std::strcmp(event, "final") == 0) {
            cJSON_Delete(root);
            break;
        } else if (std::strcmp(event, "error") == 0) {
            cJSON* errorItem = cJSON_GetObjectItem(root, "error");
            char* errStr = errorItem ? cJSON_PrintUnformatted(errorItem) : nullptr;
            ESP_LOGE(TAG, "TTS 3.0 error event: %s", errStr ? errStr : "unknown");
            if (errStr) cJSON_free(errStr);
            cJSON_Delete(root);
            return {};
        }
        // ready / alignment 等事件直接跳过

        cJSON_Delete(root);
    }
    return combinedAudioData;
}

bool GreenService::PlaySound(const std::vector<uint8_t>& audioData) {
    // 如果有解码的音频数据，则播放
    if (!audioData.empty()) {
        std::string_view audioView(
            reinterpret_cast<const char*>(audioData.data()),
            audioData.size()
        );
        auto codec = Board::GetInstance().GetAudioCodec();
        codec->EnableOutput(true);
        Application::GetInstance().PlaySound(audioView);
        return true;
    } else {
        ESP_LOGE(TAG, "No audio data to play");
        return false;
    }
}

bool GreenService::SetDeviceState() {
    try {
        auto& app = Application::GetInstance();
        if (app.GetDeviceState() == kDeviceStateSpeaking) {
            if (app.speak_count >= 1) {
                // 小爱音箱回复后更新状态see GreenService.SetDeviceState()
                app.speak_count++;
                ESP_LOGI(TAG, "Greenyi: speak_count: %d", app.speak_count);
                // 新增判断：当speak_count大于等于SPEAK_COUNT_STOP时设置设备状态为空闲
                if (app.speak_count >= GreenConfig::SPEAK_COUNT_STOP) {
                    // 在自动模式下，等待播放队列变为空后再启用语音处理
                    // 这可以防止因网络抖动导致 STOP 到达过晚时音频被截断
                    app.GetAudioService().WaitForPlaybackQueueEmpty();
                    app.CloseAudioChannel();
                } else {
                    app.SetDeviceState(kDeviceStateListening);
                }
            }
        }
        return true;
    } catch (...) {
        return false;
    }
}

bool GreenService::ProcessTTS(const std::string& text) {
    std::string response;

    // 1. 设置显示消息
    if (!SetChatMessage(text)) {
        ESP_LOGW(TAG, "Failed to set chat message");
    }

    // 2. 发送TTS请求
    if (!SendTTSRequest(text, response)) {
        ESP_LOGE(TAG, "TTS request failed");
        return false;
    }

    // 3. 解析音频数据
    std::vector<uint8_t> audioData = ParseAudioData(response);
    if (audioData.empty()) {
        ESP_LOGE(TAG, "No audio data parsed");
        return false;
    }

    // 4. 播放音频
    if (!PlaySound(audioData)) {
        ESP_LOGE(TAG, "Audio playback failed");
        return false;
    }
    
    return true;
}


// 新增总方法，总方法里面调用其他的各个方法
bool GreenService::Process(const std::string& text) {

    // 处理TTS
    ProcessTTS(text);

    // 设置设备状态
    if (!SetDeviceState()) {
        ESP_LOGE(TAG, "Failed to set device state");
        return false;
    }

    return true;
}
