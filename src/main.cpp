#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/utils/web.hpp>
#include <cmath>
#include <sstream>
#include <vector>

using namespace geode::prelude;

// Builds a vanilla GD object string with 50 independent quantum outcomes + midpoint intro
static std::string buildQuantumLevelString(const std::vector<uint32_t>& qWords) {
    std::ostringstream ss;

    // 1. Flat starting runway (10 normal blocks, obj ID 1) from X=15 to X=285 at ground Y=15
    for (int i = 0; i < 10; ++i) {
        int x = 15 + i * 30;
        ss << "1,1,2," << x << ",3,15;";
    }

    // 2. Midpoint target marker at X=360, Y=1215 (~40 blocks high, safely below 88.5 ceiling)
    // Group 1 = Midpoint marker
    ss << "1,1764,2,360,3,1215,57,1,21,1;";

    // Teleport Trigger (obj ID 747) at X=300 that warps player to Midpoint (Group 1)
    ss << "1,747,2,300,3,45,51,1;";

    // 3. Persistent Attempt Counter (Item ID 1)
    // Item Persistent Trigger (obj ID 3641) on Item ID 1
    ss << "1,3641,2,30,3,135,80,1,491,1;";
    // Item Edit Trigger (obj ID 3619): Add +1 to Item ID 1 on every start
    ss << "1,3619,2,60,3,135,80,1,476,1,480,1;";

    // 4. Generate 50 mathematically independent quantum launch tuples (U1=Height, U2=Speed, U3=Gravity)
    const int numTuples = 50;
    const double twoPow32 = 4294967296.0;

    for (int i = 0; i < numTuples; ++i) {
        // Strict statistical independence: 3 separate 32-bit quantum words per tuple
        double u1 = static_cast<double>(qWords[i * 3 + 0]) / twoPow32; // Height uniform [0,1)
        double u2 = static_cast<double>(qWords[i * 3 + 1]) / twoPow32; // Speed uniform [0,1)
        double u3 = static_cast<double>(qWords[i * 3 + 2]) / twoPow32; // Gravity uniform [0,1)

        // Map U1 cleanly to safe arena height: Y = 450 (15 blocks) to Y = 2250 (75 blocks)
        // Midpoint is Y = 1215 (~40 blocks)
        int targetY = static_cast<int>(std::round(450.0 + u1 * 1800.0));
        bool aboveMid = targetY > 1215;

        // Direction: Above midpoint -> point down (180 deg); Below midpoint -> point up (0 deg)
        int rotation = aboveMid ? 180 : 0;

        // Independent extreme Static Force (26.0 to 42.0 - faster than human reaction time)
        float staticForce = static_cast<float>(26.0 + u2 * 16.0);

        // Conditional independent Bernoulli trial: 40% chance of surprise Gravity Flip when below midpoint
        bool flipGravity = (!aboveMid && u3 < 0.40);

        int targetGroup = 10 + i;
        int triggerGroup = 110 + i;
        int colX = 450 + i * 30;

        // Invisible directional target marker (obj ID 1764, Alpha/Hidden)
        ss << "1,1764,2,390,3," << targetY << ",6," << rotation << ",57," << targetGroup << ",21,1;";

        // Spawn-triggered Teleport Trigger (obj ID 747) with Static Force & optional Gravity Flip
        // Property 51 = Target Group, 62 = Spawn Triggered, 87 = Multi-Trigger, 355 = Static Force
        ss << "1,747,2," << colX << ",3,165,51," << targetGroup
           << ",57," << triggerGroup << ",62,1,87,1,355," << staticForce;
        if (flipGravity) {
            ss << ",354,1"; // Flip gravity flag
        }
        ss << ";";

        // Item Compare Trigger (obj ID 3620): If Item ID 1 == (i + 1), spawn triggerGroup
        ss << "1,3620,2," << colX << ",3,225,80,1,476," << (i + 1)
           << ",51," << triggerGroup << ",482,0;";
    }

    // Wrap Item ID 1 back to 1 when Item ID 1 > 50
    ss << "1,3620,2,330,3,135,80,1,476,50,51,2,482,1;";
    ss << "1,3619,2,330,3,195,80,1,476,1,57,2,62,1,87,1;";

    return ss.str();
}

class $modify(QuantumEditorPauseLayer, EditorPauseLayer) {
    struct Fields {
        EventListener<web::WebTask> m_listener;
    };

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorPauseLayer::init(editorLayer)) return false;

        auto menu = this->getChildByID("small-actions-menu");
        if (!menu) {
            menu = this->getChildByID("actions-menu");
        }

        auto spr = ButtonSprite::create("Quantum Gen", "goldFont.fnt", "GJ_button_04.png", 0.7f);
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(QuantumEditorPauseLayer::onQuantumGenerate)
        );

        if (menu) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }

    void onQuantumGenerate(CCObject*) {
        Notification::create("Fetching live quantum numbers...", NotificationIcon::Loading)->show();

        // Fetch 150 uint32 words (50 independent 3-tuples) from ANU QRNG API
        auto req = web::WebRequest();
        m_fields->m_listener.bind([this](web::WebTask::Event* e) {
            if (auto res = e->getValue()) {
                if (!res->ok()) {
                    FLAlertLayer::create("QRNG Error", "Failed to reach Quantum API. Check internet and try again.", "OK")->show();
                    return;
                }

                auto json = res->json();
                if (!json) {
                    FLAlertLayer::create("Parse Error", "Invalid JSON from Quantum API.", "OK")->show();
                    return;
                }

                std::vector<uint32_t> qWords;
                auto dataArr = (*json)["data"].asArray();
                if (dataArr) {
                    for (auto& val : *dataArr) {
                        if (auto num = val.asUInt()) {
                            qWords.push_back(static_cast<uint32_t>(*num));
                        }
                    }
                }

                if (qWords.size() < 150) {
                    FLAlertLayer::create("QRNG Error", "Not enough quantum bytes returned.", "OK")->show();
                    return;
                }

                std::string objString = buildQuantumLevelString(qWords);
                if (auto editor = LevelEditorLayer::get()) {
                    editor->createObjectsFromString(objString, true, true);
                    FLAlertLayer::create(
                        "Quantum Start Built!",
                        "50 independent quantum launches + midpoint intro added! Save and playtest.",
                        "Awesome"
                    )->show();
                }
            }
        });

        m_fields->m_listener.setFilter(
            req.get("https://anu.edu.au")
        );
    }
};
