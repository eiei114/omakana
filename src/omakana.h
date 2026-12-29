#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <fcitx/addonfactory.h>
#include <fcitx/addoninstance.h>
#include <fcitx/addonmanager.h>
#include <fcitx/inputcontextproperty.h>
#include <fcitx/inputmethodengine.h>
#include <fcitx/instance.h>

#include "homophones.h"
#include "learning.h"
#include "words.h"
#include "zenz.h"

namespace fcitx {

class OmakanaState;

class OmakanaEngine : public InputMethodEngine {
public:
    explicit OmakanaEngine(Instance *instance);

    void activate(const InputMethodEntry &entry,
                  InputContextEvent &event) override;
    void deactivate(const InputMethodEntry &entry,
                    InputContextEvent &event) override;
    void keyEvent(const InputMethodEntry &entry,
                  KeyEvent &keyEvent) override;
    void reset(const InputMethodEntry &entry,
               InputContextEvent &event) override;

    OmakanaState *state(InputContext *ic);
    std::string convert(const std::string &katakana);
    std::string convertMixed(const std::string &katakana);
    std::vector<std::string> englishForKatakana(const std::string &katakana) const;
    const Homophones &homophones() const { return homophones_; }
    // 打ち間違いを直した入力を、自然な順に返す。直す必要も見込みもなければ空。
    // suggestion は、元のままでもかなとして読める入力か。直した案は控えめに出す。
    std::vector<std::string> fixTypos(const std::string &raw, bool *suggestion = nullptr) const;
    // ひらがなの読みを変換する。結果を読みのとおりに読めないときは、区切って変換し直す。
    // 読めなかった変換結果は misread に入れる。
    std::string convertReading(const std::string &hiragana, std::string *misread = nullptr);
    // 利用者の辞書を使った変換。使える語がなければ空。
    std::vector<std::string> userCandidates(const std::string &hiragana);
    // 打ったキーの読みが、そのまま利用者の辞書の語か。
    bool isUserWord(const std::string &raw);
    const Learning &learning() const { return learning_; }
    void learn(const std::string &raw, const std::string &first,
               const std::string &chosen);
    Instance *instance() { return instance_; }

private:
    Instance *instance_;
    FactoryFor<OmakanaState> factory_;
    Zenz zenz_;
    std::unordered_map<std::string, std::vector<std::string>> loanwords_;
    std::unordered_map<std::string, std::string> convertCache_;
    Homophones homophones_;
    Learning learning_;
    UserWords userWords_;
};

class OmakanaEngineFactory : public AddonFactory {
public:
    AddonInstance *create(AddonManager *manager) override {
        return new OmakanaEngine(manager->instance());
    }
};

} // namespace fcitx
