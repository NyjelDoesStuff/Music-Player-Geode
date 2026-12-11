#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <filesystem>
#include <vector>
#include <algorithm>

using namespace geode::prelude;
namespace fs = std::filesystem;

class MusicPlayerManager {
public:
    std::vector<fs::path> playlist;
    int currentIndex = -1;
    bool isPlayingCustom = false;
    bool isGameplayActive = false;

    static MusicPlayerManager& get() {
        static MusicPlayerManager instance;
        return instance;
    }

    fs::path getMusicFolder() {
        auto dir = Mod::get()->getConfigDir() / "music";
        std::error_code ec;
        if (!fs::exists(dir, ec)) {
            fs::create_directories(dir, ec);
        }
        return dir;
    }

    void scanSongs() {
        playlist.clear();
        auto dir = getMusicFolder();
        std::error_code ec;
        for (const auto& entry : fs::directory_iterator(dir, ec)) {
            if (entry.is_regular_file()) {
                auto ext = entry.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                if (ext == ".mp3" || ext == ".ogg" || ext == ".wav") {
                    playlist.push_back(entry.path());
                }
            }
        }
        std::sort(playlist.begin(), playlist.end());
    }

    void playTrack(int index) {
        if (isGameplayActive || playlist.empty()) return;
        if (index < 0 || index >= static_cast<int>(playlist.size())) {
            index = 0;
        }

        currentIndex = index;
        isPlayingCustom = true;

        auto engine = FMODAudioEngine::sharedEngine();
        engine->stopAllMusic(true);
        engine->playMusic(playlist[currentIndex].string(), true, 0.5f, 0);
    }

    void stopCustomMusic() {
        if (!isPlayingCustom) return;
        isPlayingCustom = false;
        FMODAudioEngine::sharedEngine()->stopAllMusic(true);
    }

    void nextTrack() {
        if (playlist.empty()) return;
        playTrack((currentIndex + 1) % playlist.size());
    }

    void prevTrack() {
        if (playlist.empty()) return;
        int prev = currentIndex - 1;
        if (prev < 0) prev = static_cast<int>(playlist.size()) - 1;
        playTrack(prev);
    }

    std::string getCurrentTrackName() {
        if (!isPlayingCustom || currentIndex < 0 || currentIndex >= static_cast<int>(playlist.size())) {
            return "None (Default GD Music)";
        }
        return playlist[currentIndex].stem().string();
    }
};

class MusicPlayerPopup : public geode::Popup {
protected:
    CCLabelBMFont* m_nowPlayingLabel = nullptr;

    bool init() {
        if (!Popup::init(340.f, 240.f)) return false;

        this->setTitle("Custom Music Player");
        auto winSize = m_mainLayer->getContentSize();

        MusicPlayerManager::get().scanSongs();

        m_nowPlayingLabel = CCLabelBMFont::create(
            fmt::format("Playing: {}", MusicPlayerManager::get().getCurrentTrackName()).c_str(),
            "goldFont.fnt"
        );
        m_nowPlayingLabel->setScale(0.55f);
        m_nowPlayingLabel->limitLabelWidth(winSize.width - 40.f, 0.55f, 0.2f);
        m_nowPlayingLabel->setPosition({winSize.width / 2.f, winSize.height - 48.f});
        m_mainLayer->addChild(m_nowPlayingLabel);

        auto listBg = CCLayerColor::create({0, 0, 0, 90}, winSize.width - 40.f, 130.f);
        listBg->setPosition({20.f, 65.f});
        m_mainLayer->addChild(listBg);

        auto scroll = ScrollLayer::create({winSize.width - 40.f, 130.f});
        scroll->setPosition({20.f, 65.f});
        m_mainLayer->addChild(scroll);

        auto& songs = MusicPlayerManager::get().playlist;
        float itemHeight = 28.f;
        float totalHeight = std::max(130.f, songs.size() * itemHeight);
        scroll->m_contentLayer->setContentSize({winSize.width - 40.f, totalHeight});

        if (songs.empty()) {
            auto emptyLabel = CCLabelBMFont::create("No MP3s found in music folder!", "bigFont.fnt");
            emptyLabel->setScale(0.42f);
            emptyLabel->setPosition({(winSize.width - 40.f) / 2.f, 65.f});
            scroll->m_contentLayer->addChild(emptyLabel);
        } else {
            for (int i = 0; i < static_cast<int>(songs.size()); ++i) {
                auto menu = CCMenu::create();
                menu->setPosition({0, 0});

                auto label = CCLabelBMFont::create(songs[i].filename().string().c_str(), "chatFont.fnt");
                label->setScale(0.8f);
                label->limitLabelWidth(winSize.width - 65.f, 0.8f, 0.3f);

                auto btn = CCMenuItemSpriteExtra::create(
                    label, this, menu_selector(MusicPlayerPopup::onSelectSong)
                );
                btn->setTag(i);
                btn->setPosition({(winSize.width - 40.f) / 2.f, totalHeight - (i * itemHeight) - (itemHeight / 2.f)});

                menu->addChild(btn);
                scroll->m_contentLayer->addChild(menu);
            }
        }
        scroll->moveToTop();

        auto ctrlMenu = CCMenu::create();
        ctrlMenu->setPosition({winSize.width / 2.f, 35.f});
        m_mainLayer->addChild(ctrlMenu);

        auto prevSpr = ButtonSprite::create("Prev", "goldFont.fnt", "GJ_button_01.png", 0.7f);
        auto prevBtn = CCMenuItemSpriteExtra::create(prevSpr, this, menu_selector(MusicPlayerPopup::onPrev));

        auto stopSpr = ButtonSprite::create("Stop", "goldFont.fnt", "GJ_button_06.png", 0.7f);
        auto stopBtn = CCMenuItemSpriteExtra::create(stopSpr, this, menu_selector(MusicPlayerPopup::onStop));

        auto nextSpr = ButtonSprite::create("Next", "goldFont.fnt", "GJ_button_01.png", 0.7f);
        auto nextBtn = CCMenuItemSpriteExtra::create(nextSpr, this, menu_selector(MusicPlayerPopup::onNext));

        auto refreshSpr = ButtonSprite::create("Reload", "goldFont.fnt", "GJ_button_04.png", 0.7f);
        auto refreshBtn = CCMenuItemSpriteExtra::create(refreshSpr, this, menu_selector(MusicPlayerPopup::onRefresh));

        ctrlMenu->addChild(prevBtn);
        ctrlMenu->addChild(stopBtn);
        ctrlMenu->addChild(nextBtn);
        ctrlMenu->addChild(refreshBtn);

        ctrlMenu->setLayout(
            RowLayout::create()
                ->setGap(8.f)
                ->setAxisAlignment(AxisAlignment::Center)
        );

        return true;
    }

    void updateTitle() {
        if (m_nowPlayingLabel) {
            m_nowPlayingLabel->setString(
                fmt::format("Playing: {}", MusicPlayerManager::get().getCurrentTrackName()).c_str()
            );
            m_nowPlayingLabel->limitLabelWidth(m_mainLayer->getContentSize().width - 40.f, 0.55f, 0.2f);
        }
    }

    void onSelectSong(CCObject* sender) {
        int idx = sender->getTag();
        MusicPlayerManager::get().playTrack(idx);
        updateTitle();
    }

    void onPrev(CCObject*) {
        MusicPlayerManager::get().prevTrack();
        updateTitle();
    }

    void onNext(CCObject*) {
        MusicPlayerManager::get().nextTrack();
        updateTitle();
    }

    void onStop(CCObject*) {
        MusicPlayerManager::get().stopCustomMusic();
        GameManager::sharedState()->fadeInMenuMusic();
        updateTitle();
    }

    void onRefresh(CCObject*) {
        this->onClose(nullptr);
        MusicPlayerPopup::create()->show();
    }

public:
    static MusicPlayerPopup* create() {
        auto ret = new MusicPlayerPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        MusicPlayerManager::get().isGameplayActive = false;

        if (auto menu = this->getChildByID("right-side-menu")) {
            auto spr = CCSprite::createWithSpriteFrameName("GJ_musicOnBtn_001.png");
            spr->setScale(0.85f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(MyMenuLayer::onOpenMusicPlayer)
            );
            btn->setID("custom-music-player-btn"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }

    void onOpenMusicPlayer(CCObject*) {
        MusicPlayerPopup::create()->show();
    }
};

class $modify(GameManager) {
    void fadeInMenuMusic() {
        if (MusicPlayerManager::get().isPlayingCustom && !MusicPlayerManager::get().isGameplayActive) {
            return;
        }
        GameManager::fadeInMenuMusic();
    }
};

class $modify(PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        MusicPlayerManager::get().isGameplayActive = true;
        MusicPlayerManager::get().stopCustomMusic();
        return PlayLayer::init(level, useReplay, dontCreateObjects);
    }

    void resume() {
        MusicPlayerManager::get().isGameplayActive = true;
        MusicPlayerManager::get().stopCustomMusic();
        PlayLayer::resume();
    }

    void resumeAndRestart(bool p0) {
        MusicPlayerManager::get().isGameplayActive = true;
        MusicPlayerManager::get().stopCustomMusic();
        PlayLayer::resumeAndRestart(p0);
    }

    void onQuit() {
        MusicPlayerManager::get().isGameplayActive = false;
        PlayLayer::onQuit();
    }
};

class $modify(MyPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        MusicPlayerManager::get().isGameplayActive = false;

        if (auto menu = this->getChildByID("left-button-menu")) {
            auto spr = CCSprite::createWithSpriteFrameName("GJ_musicOnBtn_001.png");
            spr->setScale(0.85f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(MyPauseLayer::onOpenMusicPlayer)
            );
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(MyPauseLayer::onOpenMusicPlayer)
            );
            btn->setID("pause-music-player-btn"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }
    }

    void onOpenMusicPlayer(CCObject*) {
        MusicPlayerPopup::create()->show();
    }
};
