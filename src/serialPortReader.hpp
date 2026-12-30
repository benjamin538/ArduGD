#include <Geode/Geode.hpp>
#include "arduino.hpp"
#include <thread>

using namespace geode::prelude;

class SerialPortMonitor : public geode::Popup {
protected:
    std::atomic<bool> m_listening = true;

    bool init(std::string const& value) {
        auto winSize = CCDirector::get()->getWinSize();
        if (!Popup::init(winSize.width - 50.f, winSize.height - 50.f)) return false;
        //this->m_bgSprite->setColor({ 0,0,0 });
        //this->m_bgSprite->setOpacity(125.f);
        this->setTitle("Serial Port Monitor");
        this->setID("serial-monitor");

        // input
        auto input = TextInput::create(m_mainLayer->getContentWidth() - 150, "Enter message here...", "bigFont.fnt");
        input->setID("input");
        input->setAlignment(geode::Label::Alignment::Left);
        input->setFilter(" !#$%&\'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~");
        // scroll
        auto scroll = ScrollLayer::create({ winSize.width - 200, winSize.height - 150 });
        scroll->setPosition({ 50, 25 });
        scroll->setID("scroll");
        scroll->m_horizontalScrollbar->setVisible(true);
        // content
        auto content = geode::Label::create("", "chatFont.fnt");
        content->setID("content");
        content->setAnchorPoint({ 0.f, 1.f });
        content->setPositionY(scroll->m_contentLayer->getContentHeight());
        scroll->m_contentLayer->addChild(content);
        // clear
        auto clearSprite = CircleButtonSprite::createWithSpriteFrameName("serialclear.png"_spr);
        clearSprite->setScale(0.5f);
        // brand new geode::Button
        auto clear = geode::Button::createWithNode(clearSprite, [scroll](auto sender) {
            auto label = typeinfo_cast<geode::Label*>(scroll->m_contentLayer->getChildByID("content"));
            label->setString("");
            });
        // send
        auto sendSprite = CCSprite::createWithSpriteFrameName("GJ_redoBtn_001.png");
        sendSprite->setScale(0.6f);
        auto send = geode::Button::createWithNode(sendSprite, [input](auto sender) {
            auto text = input->getString();
            if (!text.empty()) std::thread([text]() {Arduino::write(text.c_str());}).detach();
            });
        // copy
        auto copySprite = CircleButtonSprite::createWithSpriteFrameName("copy.png"_spr);
        copySprite->setScale(0.5f);
        auto copy = geode::Button::createWithNode(copySprite, [scroll](auto sender) {
            auto label = typeinfo_cast<geode::Label*>(scroll->m_contentLayer->getChildByID("content"));
            clipboard::write(label->getString());
            Notification::create("Copied to clipboard", NotificationIcon::Success)->show();
            });
        // adding
        m_mainLayer->addChild(scroll);
        m_mainLayer->addChildAtPosition(input, Anchor::Top, { -50, -50 });
        m_buttonMenu->addChildAtPosition(clear, Anchor::TopRight, { -99, -50 });
        m_buttonMenu->addChildAtPosition(send, Anchor::TopRight, { -69, -50 });
        m_buttonMenu->addChildAtPosition(copy, Anchor::TopRight, { -39, -50 });
        // logic
        if (!Arduino::isOpened()) return true;
        std::thread([this]() {
            while (m_listening) {
                std::string data = Arduino::read();
                if (data.empty()) continue;
                Loader::get()->queueInMainThread([data]() {
                    // i didnt come up with better solution
                    auto scene = CCDirector::get()->getRunningScene();
                    auto popup = typeinfo_cast<SerialPortMonitor*>(scene->getChildByID("serial-monitor"));
                    if (!popup) return;
                    auto mainLayer = popup->m_mainLayer;
                    if (!mainLayer) return;
                    auto scroll = typeinfo_cast<ScrollLayer*>(mainLayer->getChildByID("scroll"));
                    auto content = typeinfo_cast<geode::Label*>(scroll->m_contentLayer->getChildByID("content"));
                    if (!content || !scroll) return;
                    std::string text = std::string(content->getString());
                    content->setString((text + data).c_str());
                    content->setPositionY(scroll->m_contentLayer->getContentHeight());
                    scroll->m_contentLayer->setContentHeight(content->getContentHeight());
                    scroll->m_contentLayer->setPositionY(0.f);
                    });
            }
            }).detach();
        return true;
    }
public:
    static SerialPortMonitor* create(std::string const& value) {
        auto ret = new SerialPortMonitor();
        if (ret->init(value)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }


    void onClose(CCObject* sender) {
        m_listening = false;
        geode::Popup::onClose(sender);
    }
};