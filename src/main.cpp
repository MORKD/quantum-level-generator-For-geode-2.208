#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/utils/web.hpp>
#include <cmath>
#include <random>
#include <sstream>
#include <vector>

using namespace geode::prelude;

// Builds a vanilla GD object string:
// 1. Cube runway -> Midpoint teleport
// 2. OG Quantum fling + Quantum effects (camera zoom, shake, color pulses) + Random pad bounce chamber
// 3. Wave portal -> Straight-line Wave corridor
static std::string buildQuantumLevelString(const std::vector<uint32_t>& qWords) {
    std::ostringstream ss;
    const double twoPow32 = 4294967296.0;

    // 1. Flat starting runway (10 normal blocks, obj ID 1) from X=15 to X=285 at ground Y=15
    for (int i = 0; i < 10; ++i) {
        int x = 15 + i * 30;
        ss << "1,1,2," << x << ",3,15;";
    }

    // 2. Midpoint target marker at X=360, Y=1215 (Group 1)
    ss << "1,1764,2,360,3,1215,57,1,21,1;";
    // Teleport Trigger (obj ID 747) at X=300 that warps player to Midpoint (Group 1)
    ss << "1,747,2,300,3,45,51,1;";

    // 3. Persistent Attempt Counter (Item ID 1)
    // Item Persistent Trigger (obj ID 3641) on Item ID 1
    ss << "1,3641,2,30,3,135,80,1,491,1;";
    // Item Edit Trigger (obj ID 3619): Add +1 to Item ID 1 on every start
    ss << "1,3619,2,60,3,135,80,1,476,1,480,1;";

    // 4. Quantum Bounce Chamber (X=315 to X=1800, 50 blocks wide)
    // Floor at Y=375, Ceiling at Y=2325, lined with quantum-chosen bounce pads!
    const int chamberBlocks = 50;
    for (int i = 0; i < chamberBlocks; ++i) {
        int x = 315 + i * 30;
        // Solid floor & ceiling blocks
        ss << "1,1,2," << x << ",3,375;";
        ss << "1,1,2," << x << ",3,2325;";

        // Use quantum entropy from qWords to pick floor & ceiling bounce pad types
        uint32_t qPad = qWords[(i * 3) % qWords.size()];
        int floorChoice = qPad & 0x3;         // 0..3
        int ceilChoice = (qPad >> 2) & 0x3;   // 0..3

        // Pad IDs: 35 = Yellow Pad, 140 = Pink Pad, 1332 = Red Pad, 67 = Blue Gravity Pad
        int padIDs[4] = {35, 140, 1332, 67};

        // Floor bounce pad (placed right on top of floor block at Y=392)
        ss << "1," << padIDs[floorChoice] << ",2," << x << ",3,392;";

        // Ceiling bounce pad (upside-down rotation=180 at Y=2308)
        ss << "1," << padIDs[ceilChoice] << ",2," << x << ",3,2308,6,180;";
    }

    // 5. Transition into Straight-Line Wave Corridor (X=1830 to X=4830)
    // Normal Gravity Portal (obj ID 10) + Wave Portal (obj ID 660) at X=1830, Y=1215
    ss << "1,10,2,1830,3,1215;";
    ss << "1,660,2,1845,3,1215;";

    // Reset Camera Zoom to 1.0x when entering the Wave corridor (obj ID 1913)
    ss << "1,1913,2,1845,3,1300,371,1.0,85,0.4;";

    // Straight-line Wave corridor: 100 blocks long (X=1860 to X=4830)
    // Floor at Y=915, Ceiling at Y=1515 (clean straight wave tunnel)
    for (int i = 0; i < 100; ++i) {
        int x = 1860 + i * 30;
        ss << "1,1,2," << x << ",3,915;";
        ss << "1,1,2," << x << ",3,1515;";
    }

    // 6. Generate 50 mathematically independent quantum launch + quantum FX tuples
    const int numTuples = 50;
    for (int i = 0; i < numTuples; ++i) {
        double u1 = static_cast<double>(qWords[i * 3 + 0]) / twoPow32; // Height [0,1)
        double u2 = static_cast<double>(qWords[i * 3 + 1]) / twoPow32; // Speed & Zoom [0,1)
        double u3 = static_cast<double>(qWords[i * 3 + 2]) / twoPow32; // Gravity & Color [0,1)

        // Map U1 cleanly inside the bounce chamber: Y = 480 to Y = 2220
        int targetY = static_cast<int>(std::round(480.0 + u1 * 1740.0));
        bool aboveMid = targetY > 1215;

        // Direction: Above midpoint -> point down (180 deg); Below midpoint -> point up (0 deg)
        int rotation = aboveMid ? 180 : 0;

        // Extreme Static Force (26.0 to 42.0)
        float staticForce = static_cast<float>(26.0 + u2 * 16.0);

        // Conditional independent Bernoulli trial: 40% chance of Gravity Flip when below midpoint
        bool flipGravity = (!aboveMid && u3 < 0.40);

        // Quantum Visual FX parameters derived from u1, u2, u3
        float quantumZoom = static_cast<float>(0.75 + u2 * 0.55); // 0.75x to 1.30x warp
        float shakeStrength = static_cast<float>(1.5 + u1 * 3.5); // 1.5 to 5.0 quantum jitter
        int qR = static_cast<int>(std::round(80.0 + u3 * 175.0));  // Quantum RGB hue
        int qG = static_cast<int>(std::round(40.0 + u1 * 180.0));
        int qB = 255; // Deep quantum electric blue/violet/cyan spectrum

        int targetGroup = 10 + i;
        int triggerGroup = 110 + i;
        int colX = 450 + i * 30;

        // Invisible directional target marker (obj ID 1764, Alpha/Hidden)
        ss << "1,1764,2,390,3," << targetY << ",6," << rotation << ",57," << targetGroup << ",21,1;";

        // Spawn-triggered Teleport Trigger (obj ID 747) with Static Force & optional Gravity Flip
        ss << "1,747,2," << colX << ",3,165,51," << targetGroup
           << ",57," << triggerGroup << ",62,1,87,1,355," << staticForce;
        if (flipGravity) {
            ss << ",354,1";
        }
        ss << ";";

        // Quantum Effect 1: Spawn-triggered Pulse Trigger (obj ID 1006) flashing BG (Channel 1000)
        ss << "1,1006,2," << colX << ",3,285,57," << triggerGroup << ",62,1,87,1"
           << ",7," << qR << ",8," << qG << ",9," << qB
           << ",23,1000,45,0.05,46,0.25,47,0.45;";

        // Quantum Effect 2: Spawn-triggered Camera Zoom Trigger (obj ID 1913)
        ss << "1,1913,2," << colX << ",3,315,57," << triggerGroup << ",62,1,87,1"
           << ",371," << quantumZoom << ",85,0.25;";

        // Quantum Effect 3: Spawn-triggered Camera Shake Trigger (obj ID 1520)
        ss << "1,1520,2," << colX << ",3,345,57," << triggerGroup << ",62,1,87,1"
           << ",75," << shakeStrength << ",84,12.0,85,0.35;";

        // Item Compare Trigger (obj ID 3620): If Item ID 1 == (i + 1), spawn triggerGroup
        ss << "1,3620,2," << colX << ",3,225,80,1,476," << (i + 1)
           << ",51," << triggerGroup << ",482,0;";
    }

    // Wrap Item ID 1 back to 1 when Item ID 1 > 50
    ss << "1,3620,2,330,3,135,80,1,476,50,51,2,482,1;";
    ss << "1,3619,2,330,3,195,80,1,476,1,57,2,62,1,87,1;";

    return ss.str();
}

static std::vector<uint32_t> generateFallbackWords(size_t count) {
    std::random_device rd;
    std::vector<uint32_t> words;
    words.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        words.push_back(rd());
    }
    return words;
}

class $modify(QuantumEditorPauseLayer, EditorPauseLayer) {
    struct Fields {
        async::TaskHolder<web::WebResponse> m_listener;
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

    void spawnGeneratedLevel(const std::vector<uint32_t>& qWords, bool usedFallback) {
        std::string objString = buildQuantumLevelString(qWords);
        if (auto editor = LevelEditorLayer::get()) {
            editor->createObjectsFromString(objString, true, true);
            FLAlertLayer::create(
                "Quantum Level Built!",
                usedFallback
                    ? "ANU API was busy—built quantum fling, bounce pads, quantum FX & Wave corridor using hardware randomness!"
                    : "50 live ANU quantum flings, random bounce pads, quantum FX & Wave corridor generated!",
                "Awesome"
            )->show();
        }
    }

    void onQuantumGenerate(CCObject*) {
        Notification::create("Fetching live quantum numbers...", NotificationIcon::Loading)->show();

        auto req = web::WebRequest();
        m_fields->m_listener.spawn(
            req.get("https://anu.edu.au"),
            [this](web::WebResponse res) {
                std::vector<uint32_t> qWords;
                bool usedFallback = false;

                if (res.ok()) {
                    if (auto jsonRes = res.json()) {
                        auto json = jsonRes.unwrap();
                        if (auto dataArr = json["data"].asArray()) {
                            for (auto& val : dataArr.unwrap()) {
                                if (auto num = val.asUInt()) {
                                    qWords.push_back(static_cast<uint32_t>(num.unwrap()));
                                }
                            }
                        }
                    }
                }

                if (qWords.size() < 150) {
                    qWords = generateFallbackWords(150);
                    usedFallback = true;
                }

                this->spawnGeneratedLevel(qWords, usedFallback);
            }
        );
    }
};
