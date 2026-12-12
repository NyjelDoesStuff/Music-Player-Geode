#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/cocos/touch_dispatcher/CCTouchDispatcher.h>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Label.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/file.hpp>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <functional>
#include <iterator>
#include <utility>
#include <vector>
#include <algorithm>

using namespace geode::prelude;
namespace fs = std::filesystem;

class MusicPlayerManager {
public:
    std::vector<fs::path> playlist;
    std::vector<fs::path> playHistory;
    size_t omittedTrackCount = 0;
    int currentIndex = -1;
    int historyPosition = -1;
    bool isPlayingCustom = false;
    bool isGameplayActive = false;
    bool isEditingLevel = false;
    bool isPauseMenuActive = false;

    static MusicPlayerManager& get() {
        static MusicPlayerManager instance;
        return instance;
    }

    fs::path getMusicFolder() {
        auto configStr = Mod::get()->getConfigDir().string();

        fs::path dir = fs::path(configStr) / "music";
        std::error_code ec;
        if (!fs::exists(dir, ec)) {
            fs::create_directories(dir, ec);
        }
        return dir;
    }

    void scanSongs() {
        auto currentTrack = currentIndex >= 0 && currentIndex < static_cast<int>(playlist.size())
            ? playlist[currentIndex]
            : fs::path{};
        std::vector<std::pair<fs::file_time_type, fs::path>> songs;
        auto dir = getMusicFolder();
        std::error_code ec;
        fs::directory_iterator end;
        for (fs::directory_iterator it(dir, ec); !ec && it != end; it.increment(ec)) {
            const auto& entry = *it;
            if (entry.is_regular_file()) {
                auto ext = entry.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char ch) {
                    return static_cast<char>(std::tolower(ch));
                });
                if (ext == ".mp3" || ext == ".ogg" || ext == ".wav") {
                    std::error_code timeError;
                    auto modified = fs::last_write_time(entry.path(), timeError);
                    if (timeError) modified = fs::file_time_type::min();
                    songs.emplace_back(modified, entry.path());
                }
            }
        }
        std::sort(songs.begin(), songs.end(), [](const auto& a, const auto& b) {
            if (a.first != b.first) return a.first > b.first;
            return a.second.filename().string() < b.second.filename().string();
        });

        omittedTrackCount = songs.size() > 100 ? songs.size() - 100 : 0;
        if (songs.size() > 100) {
            songs.resize(100);
        }

        playlist.clear();
        for (auto& song : songs) {
            playlist.push_back(std::move(song.second));
        }

        currentIndex = -1;
        if (!currentTrack.empty()) {
            auto current = std::find(playlist.begin(), playlist.end(), currentTrack);
            if (current != playlist.end()) {
                currentIndex = static_cast<int>(std::distance(playlist.begin(), current));
            } else if (isPlayingCustom) {
                stopCustomMusic();
            }
        }
    }

    void startMenuMusic() {
        if (isGameplayActive) return;

        scanSongs();
        if (playlist.empty()) return;

        if (isPlayingCustom && currentIndex >= 0 && currentIndex < static_cast<int>(playlist.size())) {
            return;
        }

        auto index = currentIndex >= 0 && currentIndex < static_cast<int>(playlist.size())
            ? currentIndex
            : 0;
        playTrack(index);
    }

    void playTrack(int index, bool recordHistory = true) {
        if (isGameplayActive || playlist.empty()) return;
        if (index < 0 || index >= static_cast<int>(playlist.size())) {
            index = 0;
        }

        currentIndex = index;
        isPlayingCustom = true;
        if (recordHistory) {
            if (historyPosition >= 0 &&
                historyPosition + 1 < static_cast<int>(playHistory.size())) {
                playHistory.resize(historyPosition + 1);
            }
            if (historyPosition < 0 || playHistory[historyPosition] != playlist[currentIndex]) {
                playHistory.push_back(playlist[currentIndex]);
                historyPosition = static_cast<int>(playHistory.size()) - 1;
            }
        }

        auto engine = FMODAudioEngine::sharedEngine();
        engine->stopAllMusic(true);
        engine->playMusic(
            playlist[currentIndex].string(),
            Mod::get()->getSettingValue<bool>("loop-track"),
            0.5f,
            0
        );
    }

    void stopCustomMusic() {
        if (!isPlayingCustom) return;
        isPlayingCustom = false;
        FMODAudioEngine::sharedEngine()->stopAllMusic(true);
    }

    void nextTrack() {
        if (playlist.empty()) return;
        if (currentIndex < 0) {
            playTrack(0);
        } else if (currentIndex > 0) {
            playTrack(currentIndex - 1);
        }
    }

    void prevTrack() {
        for (auto previous = historyPosition - 1; previous >= 0; --previous) {
            auto track = std::find(playlist.begin(), playlist.end(), playHistory[previous]);
            if (track == playlist.end()) continue;
            historyPosition = previous;
            playTrack(static_cast<int>(std::distance(playlist.begin(), track)), false);
            return;
        }
    }

    std::string getCurrentTrackName() {
        if (currentIndex < 0 || currentIndex >= static_cast<int>(playlist.size())) {
            return "No track selected";
        }
        return playlist[currentIndex].stem().string();
    }
};

class MusicEditorButton : public CCLayer {
    std::function<void()> m_onClick;
    CCPoint m_touchStart;
    CCPoint m_touchOrigin;
    bool m_wasDragged = false;

    void clampPositionToParent() {
        auto parent = this->getParent();
        if (!parent) return;

        auto parentSize = parent->getContentSize();
        auto halfWidth = this->getContentSize().width * this->getScaleX() / 2.f;
        auto halfHeight = this->getContentSize().height * this->getScaleY() / 2.f;
        auto minX = std::min(halfWidth, parentSize.width / 2.f);
        auto maxX = std::max(parentSize.width - halfWidth, parentSize.width / 2.f);
        auto minY = std::min(halfHeight, parentSize.height / 2.f);
        auto maxY = std::max(parentSize.height - halfHeight, parentSize.height / 2.f);

        this->setPosition({
            std::clamp(this->getPositionX(), minX, maxX),
            std::clamp(this->getPositionY(), minY, maxY)
        });
    }

    void savePosition() {
        Mod::get()->setSavedValue<float>("editor-music-icon-x", this->getPositionX());
        Mod::get()->setSavedValue<float>("editor-music-icon-y", this->getPositionY());
    }

public:
    static MusicEditorButton* create(std::function<void()> onClick) {
        auto ret = new MusicEditorButton();
        if (ret && ret->init(std::move(onClick))) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool init(std::function<void()> onClick) {
        if (!CCLayer::init()) return false;

        m_onClick = std::move(onClick);
        this->setContentSize({44.f, 44.f});
        this->setAnchorPoint({0.5f, 0.5f});

        auto icon = CCSprite::createWithSpriteFrameName("GJ_musicOnBtn_001.png");
        if (!icon) return false;
        icon->setScale(0.85f);
        icon->setOpacity(185);
        icon->setPosition({22.f, 22.f});
        this->addChild(icon);

        this->setTouchEnabled(true);
        return true;
    }

    void registerWithTouchDispatcher() override {
        CCTouchDispatcher::get()->addTargetedDelegate(
            this, kCCMenuHandlerPriority - 1, true
        );
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        auto localPoint = this->convertToNodeSpace(touch->getLocation());
        auto size = this->getContentSize();
        if (!CCRect(0.f, 0.f, size.width, size.height).containsPoint(localPoint)) {
            return false;
        }

        m_touchStart = touch->getLocation();
        m_touchOrigin = this->getPosition();
        m_wasDragged = false;
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        auto delta = touch->getLocation() - m_touchStart;
        if (!m_wasDragged && std::hypot(delta.x, delta.y) >= 8.f) {
            m_wasDragged = true;
        }
        if (!m_wasDragged) return;

        auto parent = this->getParent();
        if (!parent) return;

        auto start = parent->convertToNodeSpace(m_touchStart);
        auto current = parent->convertToNodeSpace(touch->getLocation());
        this->setPosition(m_touchOrigin + current - start);
        this->clampPositionToParent();
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        if (m_wasDragged) {
            this->savePosition();
        } else if (m_onClick) {
            m_onClick();
        }
        m_wasDragged = false;
    }

    void ccTouchCancelled(CCTouch*, CCEvent*) override {
        if (m_wasDragged) this->savePosition();
        m_wasDragged = false;
    }

    void setClampedPosition(CCPoint position) {
        this->setPosition(position);
        this->clampPositionToParent();
    }
};

class MusicInfoPopup : public geode::Popup {
    bool init() {
        auto screenSize = CCDirector::sharedDirector()->getWinSize();
#if defined(GEODE_IS_ANDROID) || defined(GEODE_IS_IOS)
        constexpr bool useScroll = true;
        auto width = std::min(360.f, screenSize.width - 24.f);
        auto height = std::min(330.f, screenSize.height - 24.f);
#else
        constexpr bool useScroll = false;
        auto width = std::min(520.f, screenSize.width - 48.f);
        auto height = std::min(420.f, screenSize.height - 48.f);
#endif
        if (!Popup::init(width, height)) return false;

        this->setTitle("Musictify Info");
        auto size = m_mainLayer->getContentSize();
        constexpr float panelInset = 16.f;
        auto panelWidth = size.width - panelInset * 2.f;
        auto panelHeight = size.height - 72.f;
        auto panel = CCLayerColor::create({41, 27, 20, 255}, panelWidth, panelHeight);
        panel->setOpacity(230);
        panel->setPosition({panelInset, 24.f});
        m_mainLayer->addChild(panel);

        auto label = geode::Label::create(
            "Use only music you own or have permission to use. Imported files stay on this device and are not uploaded by Musictify.\n\nSupported files: MP3, OGG, WAV.\n\nThe playlist shows the 100 newest tracks at most. Rank #1 is the newest; tracks are numbered down the list. Tap any row in the player to play it. The current track glows green. Previous follows play history; Next Up moves toward higher-ranked, newer tracks.\n\nMusic plays in menus and loading screens, then stops when gameplay starts or resumes. The player is available from the pause menu. In the level editor, use the translucent draggable music icon on the building canvas. Pause and editor autoplay can be changed in Geode settings.\n\nFollow Geometry Dash and Geode rules. Do not distribute copyrighted music.",
            "bigFont.fnt"
        );
        label->setAlignment(geode::Label::Alignment::Center);
        label->setAnchorPoint({0.5f, 1.f});

        if (useScroll) {
            auto viewWidth = panelWidth - 20.f;
            auto viewHeight = panelHeight - 20.f;
            auto scroll = ScrollLayer::create({viewWidth, viewHeight});
            scroll->setPosition({panelInset + 10.f, 34.f});
            m_mainLayer->addChild(scroll);

            label->setBreakWords(true);
            label->setMaxWidth(viewWidth / 0.65f);
            label->setScale(0.65f);
            label->validate();

            auto labelSize = label->getContentSize();
            auto contentHeight = std::max(viewHeight, labelSize.height * 0.65f + 20.f);
            scroll->m_contentLayer->setContentSize({viewWidth, contentHeight});
            label->setPosition({viewWidth / 2.f, contentHeight - 10.f});
            scroll->m_contentLayer->addChild(label);
            scroll->moveToTop();
        } else {
            label->setFitBox({panelWidth - 20.f, panelHeight - 20.f}, 0.65f);
            label->validate();
            label->setPosition({size.width / 2.f, 24.f + panelHeight - 10.f});
            m_mainLayer->addChild(label);
        }
        return true;
    }

public:
    static MusicInfoPopup* create() {
        auto ret = new MusicInfoPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class MusicTrackInfoPopup : public geode::Popup {
    bool init(fs::path const& track, int rank) {
        auto screenSize = CCDirector::sharedDirector()->getWinSize();
#if defined(GEODE_IS_ANDROID) || defined(GEODE_IS_IOS)
        auto width = std::min(320.f, screenSize.width - 24.f);
        auto height = std::min(220.f, screenSize.height - 24.f);
#else
        auto width = std::min(420.f, screenSize.width - 48.f);
        auto height = std::min(240.f, screenSize.height - 48.f);
#endif
        if (!Popup::init(width, height)) return false;

        this->setTitle("Track Information");
        auto size = m_mainLayer->getContentSize();
        constexpr float panelInset = 16.f;
        auto panelWidth = size.width - panelInset * 2.f;
        auto panelHeight = size.height - 72.f;
        auto panel = CCLayerColor::create({41, 27, 20, 255}, panelWidth, panelHeight);
        panel->setOpacity(230);
        panel->setPosition({panelInset, 24.f});
        m_mainLayer->addChild(panel);

        std::error_code sizeError;
        auto fileSize = fs::file_size(track, sizeError);
        std::string sizeText = "Unavailable";
        if (!sizeError) {
            constexpr const char* units[] = {"B", "KB", "MB", "GB", "TB"};
            double displaySize = static_cast<double>(fileSize);
            size_t unit = 0;
            while (displaySize >= 1024.0 && unit < std::size(units) - 1) {
                displaySize /= 1024.0;
                ++unit;
            }
            sizeText = fmt::format("{:.1f} {}", displaySize, units[unit]);
        }

        auto format = track.extension().string();
        std::transform(format.begin(), format.end(), format.begin(), [](unsigned char ch) {
            return static_cast<char>(std::toupper(ch));
        });
        auto details = fmt::format(
            "{}\n\nPlaylist rank: #{}\nFile: {}\nFormat: {}\nSize: {}",
            track.stem().string(),
            rank,
            track.filename().string(),
            format.empty() ? "Unknown" : format,
            sizeText
        );
        auto label = geode::Label::create(details, "bigFont.fnt");
        label->setAlignment(geode::Label::Alignment::Center);
        label->setBreakWords(true);
        label->setFitBox({panelWidth - 20.f, panelHeight - 20.f}, 0.6f);
        label->validate();
        label->setPosition({size.width / 2.f, 24.f + panelHeight / 2.f});
        m_mainLayer->addChild(label);
        return true;
    }

public:
    static MusicTrackInfoPopup* create(fs::path const& track, int rank) {
        auto ret = new MusicTrackInfoPopup();
        if (ret->init(track, rank)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class MusicPlayerPopup : public geode::Popup {
protected:
    geode::Label* m_nowPlayingLabel = nullptr;
    CCMenuItemSpriteExtra* m_playButton = nullptr;
    CCMenuItemSpriteExtra* m_prevButton = nullptr;
    CCMenuItemSpriteExtra* m_nextButton = nullptr;
    std::vector<CCLayerColor*> m_trackGlows;
    std::vector<geode::Label*> m_trackLabels;
    bool m_translucent = false;

    bool init() {
        auto screenSize = CCDirector::sharedDirector()->getWinSize();
        auto popupWidth = std::min(360.f, screenSize.width - 24.f);
        auto popupHeight = std::min(240.f, screenSize.height - 24.f);
        if (!Popup::init(popupWidth, popupHeight)) return false;

        this->setTitle("Musictify");
        auto winSize = m_mainLayer->getContentSize();

        MusicPlayerManager::get().scanSongs();

        m_nowPlayingLabel = geode::Label::create(
            fmt::format(
                "{}: {}",
                MusicPlayerManager::get().isPlayingCustom ? "Playing" : "Stopped",
                MusicPlayerManager::get().getCurrentTrackName()
            ),
            "bigFont.fnt"
        );
        m_nowPlayingLabel->setLimitLabelWidth(winSize.width - 68.f, 0.6f, 0.3f);
        m_nowPlayingLabel->setAlignment(geode::Label::Alignment::Center);
        m_nowPlayingLabel->setPosition({winSize.width / 2.f - 10.f, winSize.height - 42.f});
        m_mainLayer->addChild(m_nowPlayingLabel);

        auto infoMenu = CCMenu::create();
        infoMenu->setPosition({winSize.width - 23.f, winSize.height - 42.f});
        m_mainLayer->addChild(infoMenu);
        auto infoButton = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("!", "goldFont.fnt", "GJ_button_04.png", 0.5f),
            this,
            menu_selector(MusicPlayerPopup::onInfo)
        );
        infoMenu->addChild(infoButton);

        auto listWidth = winSize.width - 50.f;
        auto listHeight = std::clamp(winSize.height - 132.f, 70.f, 120.f);
        auto listX = (winSize.width - listWidth) / 2.f;
        auto listY = 60.f;
        auto listBg = CCLayerColor::create({41, 27, 20, 255}, listWidth, listHeight);
        listBg->setPosition({listX, listY});
        m_mainLayer->addChild(listBg);

        auto scroll = ScrollLayer::create({listWidth, listHeight});
        scroll->setPosition({listX, listY});
        m_mainLayer->addChild(scroll);

        auto& songs = MusicPlayerManager::get().playlist;
        float itemHeight = 32.f;
        float totalHeight = std::max(listHeight, songs.size() * itemHeight);
        scroll->m_contentLayer->setContentSize({listWidth, totalHeight});

        if (songs.empty()) {
            auto emptyLabel = geode::Label::create("No music files found!", "bigFont.fnt");
            emptyLabel->setScale(0.55f);
            emptyLabel->setPosition({listWidth / 2.f, listHeight / 2.f});
            scroll->m_contentLayer->addChild(emptyLabel);
        } else {
            for (int i = 0; i < static_cast<int>(songs.size()); ++i) {
                auto rowY = totalHeight - (i * itemHeight) - (itemHeight / 2.f);
                auto glow = CCLayerColor::create(
                    {90, 255, 130, 255}, listWidth - 16.f, itemHeight - 2.f
                );
                glow->setPosition({8.f, rowY - itemHeight / 2.f + 1.f});
                glow->setOpacity(0);
                scroll->m_contentLayer->addChild(glow);
                m_trackGlows.push_back(glow);

                auto menu = CCMenu::create();
                menu->setPosition({0, 0});

                auto label = geode::Label::create(
                    songs[i].filename().string(),
                    "bigFont.fnt"
                );
                label->setLimitLabelWidth(listWidth - 78.f, 0.55f, 0.3f);
                label->setAlignment(geode::Label::Alignment::Left);
                label->validate();
                m_trackLabels.push_back(label);

                auto btn = CCMenuItemSpriteExtra::create(
                    label, this, menu_selector(MusicPlayerPopup::onSelectSong)
                );
                btn->setTag(i);
                btn->setPosition({(listWidth + 62.f) / 2.f, rowY});

                auto rankLabel = geode::Label::create(fmt::format("{:>2}", i + 1), "bigFont.fnt");
                rankLabel->setScale(0.45f);
                rankLabel->setPosition({17.f, rowY});
                scroll->m_contentLayer->addChild(rankLabel, 1);

                auto infoButton = CCMenuItemSpriteExtra::create(
                    ButtonSprite::create("i", "goldFont.fnt", "GJ_button_04.png", 0.35f),
                    this,
                    menu_selector(MusicPlayerPopup::onTrackInfo)
                );
                infoButton->setTag(i);
                infoButton->setPosition({43.f, rowY});

                menu->addChild(btn);
                menu->addChild(infoButton);
                scroll->m_contentLayer->addChild(menu, 1);
            }
        }
        scroll->moveToTop();

        auto ctrlMenu = CCMenu::create();
        ctrlMenu->setPosition({winSize.width / 2.f, 27.f});
        m_mainLayer->addChild(ctrlMenu);

        m_playButton = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(
                MusicPlayerManager::get().isPlayingCustom ? "Stop" : "Play",
                "goldFont.fnt",
                MusicPlayerManager::get().isPlayingCustom ? "GJ_button_02.png" : "GJ_button_01.png",
                0.65f
            ),
            this,
            menu_selector(MusicPlayerPopup::onPlayStop)
        );
        m_prevButton = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Previous", "goldFont.fnt", "GJ_button_03.png", 0.65f),
            this,
            menu_selector(MusicPlayerPopup::onPrev)
        );
        m_nextButton = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Next Up", "goldFont.fnt", "GJ_button_03.png", 0.65f),
            this,
            menu_selector(MusicPlayerPopup::onNext)
        );
        auto importBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Add File", "goldFont.fnt", "GJ_button_04.png", 0.65f),
            this,
            menu_selector(MusicPlayerPopup::onImport)
        );

        ctrlMenu->addChild(m_playButton);
        ctrlMenu->addChild(m_prevButton);
        ctrlMenu->addChild(m_nextButton);
        ctrlMenu->addChild(importBtn);

        ctrlMenu->setLayout(
            RowLayout::create()
                ->setGap(3.f)
                ->setAutoScale(false)
                ->setAxisAlignment(AxisAlignment::Center)
        );
        ctrlMenu->updateLayout();
        updateTrackHighlight();

        return true;
    }

    void updateTitle() {
        if (m_nowPlayingLabel) {
            m_nowPlayingLabel->setText(
                fmt::format(
                    "{}: {}",
                    MusicPlayerManager::get().isPlayingCustom ? "Playing" : "Stopped",
                    MusicPlayerManager::get().getCurrentTrackName()
                )
            );
            m_nowPlayingLabel->setLimitLabelWidth(
                m_mainLayer->getContentSize().width - 76.f, 0.6f, 0.3f
            );
        }
    }

    void onInfo(CCObject*) {
        if (auto popup = MusicInfoPopup::create()) {
            popup->show();
        }
    }

    void updatePlayButton() {
        if (!m_playButton) return;

        auto isPlaying = MusicPlayerManager::get().isPlayingCustom;
        m_playButton->setNormalImage(ButtonSprite::create(
            isPlaying ? "Stop" : "Play",
            "goldFont.fnt", isPlaying ? "GJ_button_02.png" : "GJ_button_01.png", 0.65f
        ));
    }

    void updateTrackHighlight() {
        auto& player = MusicPlayerManager::get();
        if (m_playButton) {
            m_playButton->setEnabled(player.isPlayingCustom || !player.playlist.empty());
        }
        if (m_prevButton) {
            m_prevButton->setEnabled(player.historyPosition > 0);
        }
        if (m_nextButton) {
            m_nextButton->setEnabled(
                !player.playlist.empty() && (player.currentIndex < 0 || player.currentIndex > 0)
            );
        }
        for (size_t i = 0; i < m_trackGlows.size(); ++i) {
            auto isCurrent = player.isPlayingCustom && static_cast<int>(i) == player.currentIndex;
            auto glow = m_trackGlows[i];
            glow->stopAllActions();
            glow->setOpacity(isCurrent ? 105 : 0);
            if (isCurrent) {
                glow->runAction(CCRepeatForever::create(CCSequence::create(
                    CCFadeTo::create(0.5f, 55),
                    CCFadeTo::create(0.5f, 130),
                    nullptr
                )));
            }
            if (i < m_trackLabels.size()) {
                m_trackLabels[i]->setColor(isCurrent ? ccColor3B{120, 255, 145} : ccColor3B{255, 255, 255});
            }
        }
    }

    void onSelectSong(CCObject* sender) {
        int idx = sender->getTag();
        MusicPlayerManager::get().playTrack(idx);
        updateTitle();
        updatePlayButton();
        updateTrackHighlight();
    }

    void onTrackInfo(CCObject* sender) {
        auto index = sender->getTag();
        auto& songs = MusicPlayerManager::get().playlist;
        if (index < 0 || index >= static_cast<int>(songs.size())) return;
        if (auto popup = MusicTrackInfoPopup::create(songs[index], index + 1)) {
            popup->show();
        }
    }

    void onPlayStop(CCObject*) {
        auto& player = MusicPlayerManager::get();
        if (player.isPlayingCustom) {
            player.stopCustomMusic();
        } else {
            if (player.playlist.empty()) player.scanSongs();
            if (!player.playlist.empty()) {
                auto index = std::clamp(player.currentIndex, 0, static_cast<int>(player.playlist.size()) - 1);
                player.playTrack(index);
            }
        }
        updateTitle();
        updatePlayButton();
        updateTrackHighlight();
    }

    void onPrev(CCObject*) {
        MusicPlayerManager::get().prevTrack();
        updateTitle();
        updatePlayButton();
        updateTrackHighlight();
    }

    void onNext(CCObject*) {
        MusicPlayerManager::get().nextTrack();
        updateTitle();
        updatePlayButton();
        updateTrackHighlight();
    }

    void onImport(CCObject*) {
        geode::utils::file::FilePickOptions options;
        options.filters.push_back({"Music files", {"*.mp3", "*.ogg", "*.wav"}});

        Ref<MusicPlayerPopup> popup = this;
        geode::async::spawn(
            geode::utils::file::pick(geode::utils::file::PickMode::OpenFile, options),
            [popup](geode::utils::file::PickResult result) {
                if (!result.isOk()) {
                    log::error("Could not open music file picker: {}", result.unwrapErr());
                    Notification::create("Could not open file picker", NotificationIcon::Error)->show();
                    return;
                }

                auto selected = result.unwrap();
                if (!selected) return;

                const auto source = fs::path(selected->string());
                const auto extension = source.extension().string();
                auto normalizedExtension = extension;
                std::transform(
                    normalizedExtension.begin(), normalizedExtension.end(),
                    normalizedExtension.begin(), [](unsigned char ch) {
                        return static_cast<char>(std::tolower(ch));
                    }
                );
                if (normalizedExtension != ".mp3" && normalizedExtension != ".ogg" && normalizedExtension != ".wav") {
                    Notification::create("Choose an MP3, OGG, or WAV file", NotificationIcon::Warning)->show();
                    return;
                }

                auto target = MusicPlayerManager::get().getMusicFolder() / source.filename();
                std::error_code ec;
                fs::copy_file(source, target, ec);
                if (ec) {
                    log::error("Could not import music file {}: {}", source.string(), ec.message());
                    Notification::create("Could not import music file", NotificationIcon::Error)->show();
                    return;
                }
                std::error_code timestampError;
                fs::last_write_time(target, fs::file_time_type::clock::now(), timestampError);
                if (timestampError) {
                    log::warn("Could not update added music timestamp for {}: {}",
                        target.string(), timestampError.message());
                }

                auto& player = MusicPlayerManager::get();
                player.scanSongs();
                auto shouldAutoplay = player.isPauseMenuActive
                    ? Mod::get()->getSettingValue<bool>("autoplay-pause")
                    : player.isEditingLevel
                        ? Mod::get()->getSettingValue<bool>("autoplay-editor")
                        : Mod::get()->getSettingValue<bool>("autoplay-menu");
                if (!player.isPlayingCustom && !player.isGameplayActive && shouldAutoplay) {
                    player.startMenuMusic();
                }
                if (player.omittedTrackCount > 0) {
                    Notification::create(
                        "Music file added; showing the 100 newest tracks",
                        NotificationIcon::Warning
                    )->show();
                } else {
                    Notification::create("Music file added", NotificationIcon::Success)->show();
                }
                if (popup->getParent()) {
                    auto translucent = popup->m_translucent;
                    popup->onClose(nullptr);
                    MusicPlayerPopup::create(translucent)->show();
                }
            }
        );
    }

public:
    static MusicPlayerPopup* create(bool translucent = false) {
        auto ret = new MusicPlayerPopup();
        if (ret->init()) {
            ret->m_translucent = translucent;
            if (translucent && ret->m_bgSprite) {
                ret->m_bgSprite->setOpacity(185);
            }
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

static EditorUI* s_activeEditorUI = nullptr;

static void setEditorMusicButtonVisible(bool visible) {
    if (!s_activeEditorUI) return;

    if (auto existing = s_activeEditorUI->getChildByID("editor-music-player-icon"_spr)) {
        existing->removeFromParentAndCleanup(true);
    }
    if (!visible) return;

    auto musicButton = MusicEditorButton::create([] {
        if (auto popup = MusicPlayerPopup::create(true)) {
            popup->show();
        }
    });
    if (!musicButton) return;

    auto size = s_activeEditorUI->getContentSize();
    auto x = Mod::get()->getSavedValue<float>("editor-music-icon-x", size.width - 44.f);
    auto y = Mod::get()->getSavedValue<float>("editor-music-icon-y", size.height / 2.f);
    musicButton->setID("editor-music-player-icon"_spr);
    s_activeEditorUI->addChild(musicButton, 1000);
    musicButton->setClampedPosition({x, y});
}

static void applyAutoplaySetting(bool enabled, bool activeContext) {
    if (!activeContext) return;

    auto& music = MusicPlayerManager::get();
    if (enabled) {
        music.startMenuMusic();
    } else {
        music.stopCustomMusic();
    }
}

$execute {
    listenForSettingChanges<bool>("autoplay-menu", +[](bool enabled) {
        auto& music = MusicPlayerManager::get();
        applyAutoplaySetting(enabled,
            !music.isGameplayActive && !music.isEditingLevel && !music.isPauseMenuActive);
    });
    listenForSettingChanges<bool>("autoplay-pause", +[](bool enabled) {
        applyAutoplaySetting(enabled, MusicPlayerManager::get().isPauseMenuActive);
    });
    listenForSettingChanges<bool>("autoplay-editor", +[](bool enabled) {
        applyAutoplaySetting(enabled, MusicPlayerManager::get().isEditingLevel);
    });
    listenForSettingChanges<bool>("show-editor-button", +[](bool visible) {
        setEditorMusicButtonVisible(visible);
    });
}

class $modify(MyEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        s_activeEditorUI = this;
        auto& music = MusicPlayerManager::get();
        music.isGameplayActive = false;
        music.isPauseMenuActive = false;
        music.isEditingLevel = true;

        if (Mod::get()->getSettingValue<bool>("autoplay-editor")) {
            music.startMenuMusic();
        } else {
            music.stopCustomMusic();
        }

        setEditorMusicButtonVisible(Mod::get()->getSettingValue<bool>("show-editor-button"));

        return true;
    }

    void onExit() {
        if (s_activeEditorUI == this) {
            setEditorMusicButtonVisible(false);
            s_activeEditorUI = nullptr;
        }
        auto& music = MusicPlayerManager::get();
        music.isEditingLevel = false;
        EditorUI::onExit();
    }
};

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto& music = MusicPlayerManager::get();
        music.isGameplayActive = false;
        music.isEditingLevel = false;
        music.isPauseMenuActive = false;
        if (Mod::get()->getSettingValue<bool>("autoplay-menu")) {
            music.startMenuMusic();
        } else {
            music.stopCustomMusic();
        }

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
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        auto& music = MusicPlayerManager::get();
        music.isGameplayActive = true;
        music.isEditingLevel = false;
        music.isPauseMenuActive = false;
        music.stopCustomMusic();
        return PlayLayer::init(level, dontCreateObjects);
    }


    void resume() {
        auto& music = MusicPlayerManager::get();
        music.isGameplayActive = true;
        music.isPauseMenuActive = false;
        music.stopCustomMusic();
        PlayLayer::resume();
    }

    void resumeAndRestart(bool p0) {
        auto& music = MusicPlayerManager::get();
        music.isGameplayActive = true;
        music.isPauseMenuActive = false;
        music.stopCustomMusic();
        PlayLayer::resumeAndRestart(p0);
    }

    void onQuit() {
        auto& music = MusicPlayerManager::get();
        music.isGameplayActive = false;
        music.isPauseMenuActive = false;
        PlayLayer::onQuit();
    }
};

class $modify(MyPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto& music = MusicPlayerManager::get();
        music.isGameplayActive = false;
        music.isPauseMenuActive = true;
        if (Mod::get()->getSettingValue<bool>("autoplay-pause")) {
            music.startMenuMusic();
        } else {
            music.stopCustomMusic();
        }

        if (auto menu = this->getChildByID("left-button-menu")) {
            auto spr = CCSprite::createWithSpriteFrameName("GJ_musicOnBtn_001.png");
            spr->setScale(0.85f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this,  menu_selector(MyPauseLayer::onOpenMusicPlayer)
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
