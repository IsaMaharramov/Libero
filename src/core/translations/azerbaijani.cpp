#include "core/translations/translations.hpp"

#include <array>

namespace libero
{
namespace
{

constexpr std::array kTexts{
    // The preview
    Translation{"{} s", "{} san"},
    Translation{"{} per page", "hər səhifəyə {}"},
    Translation{"{} per notch", "hər addıma {}"},
    Translation{"scroll down", "aşağı sürüşdür"},
    Translation{"scroll up", "yuxarı sürüşdür"},
    Translation{"resume", "davam et"},
    Translation{"pause", "fasilə"},
    Translation{"stop", "dayandır"},
    Translation{"auto-scroll", "avtosürüşdürmə"},
    Translation{"faster", "sürətləndir"},
    Translation{"slower", "yavaşlat"},
    Translation{"press {}", "{} bas"},
    Translation{"down", "aşağı"},
    Translation{"up", "yuxarı"},
    Translation{"Scrolled down", "Aşağı sürüşdürüldü"},
    Translation{"Scrolled up", "Yuxarı sürüşdürüldü"},
    Translation{"Paused", "Fasilə verildi"},
    Translation{"Resumed", "Davam edir"},
    Translation{"Stopped scrolling", "Sürüşdürmə dayandı"},
    Translation{"Faster: {}", "Sürətləndi: {}"},
    Translation{"Slower: {}", "Yavaşladı: {}"},
    Translation{"Pressed {}", "{} basıldı"},
    Translation{"Calibrating: keep your eyes open", "Kalibrləmə: gözlərinizi açıq saxlayın"},
    Translation{"Scrolling: {}", "Sürüşdürülür: {}"},
    Translation{"Ready", "Hazırdır"},
    Translation{"{} wink", "{} göz vurma"},
    Translation{"{} winks", "{} göz vurma"},
    Translation{"{}: {}", "{}: {}"},
    Translation{"Wink {} times to resume", "Davam etmək üçün {} dəfə göz vurun"},
    Translation{"Setup: keep your eyes open", "Quraşdırma: gözlərinizi açıq saxlayın"},
    Translation{"Then wink {} times as you would to scroll",
                "Sonra sürüşdürmək üçün olduğu kimi {} dəfə göz vurun"},
    Translation{"Setup: look at the bottom", "Quraşdırma: ekranın aşağısına baxın"},
    Translation{"Read the last line on your screen", "Ekranınızdakı son sətri oxuyun"},
    Translation{"Setup: wink {} times", "Quraşdırma: {} dəfə göz vurun"},
    Translation{"Setup: {} of {} winks", "Quraşdırma: {} / {} göz vurma"},
    Translation{"Wink as you would to scroll", "Sürüşdürmək üçün olduğu kimi göz vurun"},
    Translation{"Turn on a light in front of you", "Qarşınızda işıq yandırın"},
    Translation{"Bright light behind you: close the blinds", "Arxanızda parlaq işıq var: pərdələri bağlayın"},
    Translation{"Too dark to see your face", "Üzünüzü görmək üçün çox qaranlıqdır"},
    Translation{"No face in view", "Üz görünmür"},
    Translation{"Sit facing the camera", "Üzünüzü kameraya tutub oturun"},
    Translation{"Starting", "Başlayır"},
    Translation{"Loading the face models", "Üz modelləri yüklənir"},
    Translation{"Waiting for camera {}", "{} nömrəli kamera gözlənilir"},
    Translation{"Close other apps that use the camera", "Kameranı işlədən başqa proqramları bağlayın"},
    Translation{"Settings updated", "Ayarlar yeniləndi"},
    Translation{"Recording the eyes. Press R to stop.", "Gözlər yazılır. Dayandırmaq üçün R basın."},
    Translation{"Saved {} next to settings.yml", "{} settings.yml yanında saxlanıldı"},
    Translation{"Click the window that should get the keys", "Düymələrin gedəcəyi pəncərəyə klikləyin"},
    Translation{"Setup done, settings saved", "Quraşdırma bitdi, ayarlar saxlanıldı"},
    Translation{"Setup saw no winks. Press S to run it again",
                "Quraşdırma göz vurma görmədi. Təkrarlamaq üçün S basın"},

    // The settings, in the preview and in the window on Windows
    Translation{"Settings", "Ayarlar"},
    Translation{"Arrows change, Enter saves, Esc cancels", "Oxlar dəyişir, Enter saxlayır, Esc ləğv edir"},
    Translation{"on", "açıq"},
    Translation{"off", "bağlı"},
    Translation{"{} ms", "{} ms"},
    Translation{"Automatic", "Avtomatik"},
    Translation{"Run setup", "Quraşdırmanı başlat"},
    Translation{"Scroll down winks", "Aşağı üçün göz vurma"},
    Translation{"Scroll up winks", "Yuxarı üçün göz vurma"},
    Translation{"Pause winks", "Fasilə üçün göz vurma"},
    Translation{"Auto-scroll winks", "Avtosürüşdürmə üçün göz vurma"},
    Translation{"Wink gap", "Sayma gecikməsi"},
    Translation{"Longest wink", "Ən uzun göz vurma"},
    Translation{"Count blinks", "Qırpmaları say"},
    Translation{"Shortest blink", "Ən qısa qırpma"},
    Translation{"Key 1 winks", "Düymə 1 üçün göz vurma"},
    Translation{"Key 1", "Düymə 1"},
    Translation{"Key 2 winks", "Düymə 2 üçün göz vurma"},
    Translation{"Key 2", "Düymə 2"},
    Translation{"Key 3 winks", "Düymə 3 üçün göz vurma"},
    Translation{"Key 3", "Düymə 3"},
    Translation{"Language", "Dil"},
    Translation{"Camera", "Kamera"},
    Translation{"Preview width", "Önizləmə eni"},
    Translation{"Compact preview", "Kompakt önizləmə"},
    Translation{"Always on top", "Həmişə üstdə"},
    Translation{"Start at sign-in", "Girişdə başlat"},
    Translation{"Scroll notches", "Sürüşdürmə addımları"},
    Translation{"Scroll by page", "Səhifə-səhifə sürüşdür"},
    Translation{"Auto-scroll interval", "Avtosürüşdürmə aralığı"},
    Translation{"Smooth auto-scroll", "Hamar avtosürüşdürmə"},
    Translation{"Eye close ratio", "Göz qapanma nisbəti"},
    Translation{"Eye open ratio", "Göz açılma nisbəti"},
    Translation{"Show eye openness", "Gözün açıqlığını göstər"},

    // The settings window on Windows
    Translation{"LiberoScroller settings", "LiberoScroller ayarları"},
    Translation{"Winks", "Göz vurmalar"},
    Translation{"Wink gap (ms)", "Sayma gecikməsi (ms)"},
    Translation{"Longest wink (ms)", "Ən uzun göz vurma (ms)"},
    Translation{"Shortest blink (ms)", "Ən qısa qırpma (ms)"},
    Translation{"General", "Ümumi"},
    Translation{"Scrolling", "Sürüşdürmə"},
    Translation{"Auto-scroll interval (ms)", "Avtosürüşdürmə aralığı (ms)"},
    Translation{"Eyes", "Gözlər"},
    Translation{"Keys", "Düymələr"},
    Translation{"winks press", "göz vurmada bas"},
    Translation{"Leave a key empty to press nothing.", "Boş qalan düymə heç nə basmır."},
    Translation{"The setup fits the winks and eye ratios to how you wink.",
                "Quraşdırma göz vurma ayarlarını və göz nisbətlərini sizə uyğunlaşdırır."},
    Translation{"Save", "Saxla"},
    Translation{"Cancel", "Ləğv et"},
};

} // namespace

std::span<const Translation> azerbaijani()
{
    return kTexts;
}

} // namespace libero
