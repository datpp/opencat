// Xiaozhi board for the OpenCat DIY robot dog (ESP32-S3 + PCA9685 + GY-521 + INMP441 + MAX98357A).
//
// Xiaozhi handles Wi-Fi, the microphone/speaker and the conversation with the server. OpenCat runs
// in its own task (components/opencat) and drives the servos. The MCP tools below let the LLM move
// the robot by sending OpenCat serial commands through opencat_send_command().
#include "wifi_board.h"
#include "codecs/no_audio_codec.h"
#include "application.h"
#include "button.h"
#include "config.h"
#include "mcp_server.h"
#include "led/single_led.h"
#include "opencat_bridge.h"

#include <esp_log.h>
#include <cJSON.h>
#include <string>

#define TAG "OpenCatS3Board"

namespace {

struct RobotAction {
    const char* name;
    const char* command;
    const char* description;
};

// Bittle skills that work on 180-degree servos. Flips, rolls and handstands are left out: they need
// the 270-degree range and are hard on MG90S gears.
const RobotAction kActions[] = {
    {"stand", "kup", "stand up and balance"},
    {"sit", "ksit", "sit down"},
    {"rest", "d", "lie down and relax all motors (saves battery)"},
    {"stretch", "kstr", "stretch"},
    {"butt_up", "kbuttUp", "front down, butt up"},
    {"hello", "khi", "wave hello"},
    {"high_five", "kfiv", "give a high five"},
    {"handshake", "khsk", "offer a paw to shake"},
    {"hands_up", "khu", "raise the front paws"},
    {"hug", "khg", "hug"},
    {"push_up", "kpu", "do push-ups"},
    {"one_arm_push_up", "kpu1", "do a one-arm push-up"},
    {"play_dead", "kpd", "play dead"},
    {"pee", "kpee", "lift a leg like peeing"},
    {"sniff", "ksnf", "sniff around"},
    {"scratch", "kscrh", "scratch an itch"},
    {"look_around", "kck", "look around"},
    {"nod", "knd", "nod (yes)"},
    {"dig", "kdg", "dig"},
    {"angry", "kang", "act angry"},
    {"boxing", "kbx", "boxing moves"},
    {"cheers", "kchr", "cheers"},
    {"clap", "kclap", "clap the front paws"},
    {"come_here", "kcmh", "beckon: come here"},
    {"good_boy", "kgdb", "act like a good boy"},
    {"hunt", "khunt", "hunting pose"},
    {"jump", "kjmp", "jump"},
    {"kick", "kkc", "kick"},
    {"knock", "kknock", "knock"},
    {"moonwalk", "kmw", "moonwalk"},
    {"sleep", "kzz", "go to sleep"},
    {"show_off", "kshowOff", "show off"},
    {"lucky_cat", "klucky", "lucky cat paw wave"},
};

std::string ActionNames() {
    std::string names;
    for (const auto& action : kActions) {
        if (!names.empty()) {
            names += ", ";
        }
        names += action.name;
        names += " (";
        names += action.description;
        names += ")";
    }
    return names;
}

ToolResult SendToRobot(const std::string& command, bool interrupt) {
    if (!opencat_send_command(command.c_str(), interrupt)) {
        return std::unexpected("The robot is not ready or busy, try again in a moment");
    }
    ESP_LOGI(TAG, "OpenCat <- %s", command.c_str());
    return ReturnValue{true};
}

}  // namespace

class OpenCatS3Board : public WifiBoard {
private:
    Button boot_button_;

    void InitializeButtons() {
        boot_button_.OnClick([this]() {
            auto& app = Application::GetInstance();
            if (app.GetDeviceState() == kDeviceStateStarting) {
                EnterWifiConfigMode();
                return;
            }
            app.ToggleChatState();
        });
    }

    void InitializeTools() {
        auto& mcp = McpServer::GetInstance();

        mcp.AddTool("self.robot.do_action",
            "Make the robot dog perform a built-in action or posture. action must be one of: " + ActionNames() +
            ". Use self.robot.move for walking.",
            PropertyList({Property("action", kPropertyTypeString)}),
            [](const PropertyList& properties) -> ToolResult {
                auto name = properties["action"].value<std::string>();
                for (const auto& action : kActions) {
                    if (name == action.name) {
                        return SendToRobot(action.command, true);
                    }
                }
                return std::unexpected("Unknown action '" + name + "'. Valid actions: " + ActionNames());
            });

        mcp.AddTool("self.robot.move",
            "Walk the robot dog for a number of seconds, then stand still. "
            "direction: forward, backward, left (curve left), right (curve right), turn_left or turn_right (turn on the spot). "
            "gait: walk (default, stable), trot (faster) or crawl (low and slow); ignored for backward and turns. "
            "seconds: 1-15, default 3.",
            PropertyList({
                Property("direction", kPropertyTypeString),
                Property("gait", kPropertyTypeString, std::string("walk")),
                Property("seconds", kPropertyTypeInteger, 3, 1, 15),
            }),
            [](const PropertyList& properties) -> ToolResult {
                auto direction = properties["direction"].value<std::string>();
                auto gait = properties["gait"].value<std::string>();
                int seconds = properties["seconds"].value<int>();

                std::string code;
                if (gait == "walk") {
                    code = "wk";
                } else if (gait == "trot") {
                    code = "tr";
                } else if (gait == "crawl") {
                    code = "cr";
                } else {
                    return std::unexpected("gait must be walk, trot or crawl");
                }

                std::string skill;
                if (direction == "forward") {
                    skill = code + "F";
                } else if (direction == "left") {
                    skill = code + "L";
                } else if (direction == "right") {
                    skill = code + "R";
                } else if (direction == "backward") {
                    skill = "bk";
                } else if (direction == "turn_left") {
                    skill = "vtL";
                } else if (direction == "turn_right") {
                    skill = "vtR";
                } else {
                    return std::unexpected("direction must be forward, backward, left, right, turn_left or turn_right");
                }
                // OpenCat task sequence: run the gait for N ms, then stand up.
                return SendToRobot("qk" + skill + ":" + std::to_string(seconds * 1000) + ">kup:0", true);
            });

        mcp.AddTool("self.robot.stop",
            "Stop whatever the robot dog is doing right now and stand still.",
            PropertyList(),
            [](const PropertyList& properties) -> ToolResult {
                return SendToRobot("kup", true);
            });

        mcp.AddTool("self.robot.turn_head",
            "Turn the robot dog's head left or right. angle: -90 (fully one side) to 90 (fully the other side), 0 = straight ahead.",
            PropertyList({Property("angle", kPropertyTypeInteger, -90, 90)}),
            [](const PropertyList& properties) -> ToolResult {
                return SendToRobot("m0 " + std::to_string(properties["angle"].value<int>()), true);
            });

        mcp.AddTool("self.robot.get_status",
            "Get the robot dog's state: battery voltage, whether the battery is too low to move, "
            "body orientation in degrees and the last command it executed.",
            PropertyList(),
            [](const PropertyList& properties) -> ToolResult {
                opencat_status_t status;
                opencat_get_status(&status);
                cJSON* json = cJSON_CreateObject();
                cJSON_AddNumberToObject(json, "battery_voltage", status.battery_voltage);
                cJSON_AddBoolToObject(json, "low_battery", status.low_battery);
                cJSON_AddNumberToObject(json, "yaw", status.yaw);
                cJSON_AddNumberToObject(json, "pitch", status.pitch);
                cJSON_AddNumberToObject(json, "roll", status.roll);
                cJSON_AddStringToObject(json, "last_command", status.last_command);
                cJSON_AddBoolToObject(json, "busy", status.busy);
                return ReturnValue{json};
            });

        mcp.AddTool("self.robot.send_command",
            "Advanced: send a raw OpenCat serial command when no other tool fits. "
            "Examples: 'ksit' (run skill sit), 'm0 30' (move joint 0 to 30 degrees), "
            "'m0 30 0 -30' (joint 0 to 30 then -30), 'd' (rest), "
            "'qkwkF:2000>ksit:0' (walk forward 2 s, then sit). "
            "Joints: 0 head, 8-11 shoulders (front-left, front-right, back-right, back-left), 12-15 knees in the same order.",
            PropertyList({Property("command", kPropertyTypeString)}),
            [](const PropertyList& properties) -> ToolResult {
                auto command = properties["command"].value<std::string>();
                if (command.empty() || command.size() > 100 || std::string("kmidq").find(command[0]) == std::string::npos) {
                    return std::unexpected("command must start with k, m, i, d or q and be at most 100 characters");
                }
                return SendToRobot(command, true);
            });
    }

public:
    OpenCatS3Board() : boot_button_(BOOT_BUTTON_GPIO) {
        InitializeButtons();
        InitializeTools();
        opencat_start();  // servos, IMU and the OpenCat control loop run on core 1
    }

    virtual Led* GetLed() override {
        static SingleLed led(BUILTIN_LED_GPIO);
        return &led;
    }

    virtual AudioCodec* GetAudioCodec() override {
        static NoAudioCodecSimplex audio_codec(AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
            AUDIO_I2S_SPK_GPIO_BCLK, AUDIO_I2S_SPK_GPIO_LRCK, AUDIO_I2S_SPK_GPIO_DOUT,
            AUDIO_I2S_MIC_GPIO_SCK, AUDIO_I2S_MIC_GPIO_WS, AUDIO_I2S_MIC_GPIO_DIN);
        return &audio_codec;
    }

    virtual bool GetBatteryLevel(int& level, bool& charging, bool& discharging) override {
        opencat_status_t status;
        opencat_get_status(&status);
        if (status.battery_voltage < BATTERY_ABSENT_VOLTAGE) {
            return false;  // not measured yet, or running from USB only
        }
        float ratio = (status.battery_voltage - BATTERY_EMPTY_VOLTAGE) / (BATTERY_FULL_VOLTAGE - BATTERY_EMPTY_VOLTAGE);
        level = ratio < 0 ? 0 : ratio > 1 ? 100 : static_cast<int>(ratio * 100);
        charging = false;  // the IP2326 charger state is not wired to the MCU
        discharging = true;
        return true;
    }
};

DECLARE_BOARD(OpenCatS3Board);
