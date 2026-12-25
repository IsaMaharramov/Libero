#include "core/translations/translations.hpp"

#include <array>

namespace libero
{
namespace
{

constexpr std::array kTexts{
    // The preview
    Translation{"{} s", "{} sn"},
    Translation{"{} per page", "sayfa başına {}"},
    Translation{"{} per notch", "adım başına {}"},
    Translation{"scroll down", "aşağı kaydır"},
    Translation{"scroll up", "yukarı kaydır"},
    Translation{"resume", "devam et"},
    Translation{"pause", "duraklat"},
    Translation{"stop", "durdur"},
    Translation{"auto-scroll", "otomatik kaydır"},
    Translation{"faster", "hızlandır"},
    Translation{"slower", "yavaşlat"},
    Translation{"press {}", "{} tuşuna bas"},
    Translation{"down", "aşağı"},
    Translation{"up", "yukarı"},
    Translation{"Scrolled down", "Aşağı kaydırıldı"},
    Translation{"Scrolled up", "Yukarı kaydırıldı"},
    Translation{"Paused", "Duraklatıldı"},
    Translation{"Resumed", "Devam ediyor"},
    Translation{"Stopped scrolling", "Kaydırma durdu"},
    Translation{"Faster: {}", "Hızlandı: {}"},
    Translation{"Slower: {}", "Yavaşladı: {}"},
    Translation{"Pressed {}", "{} tuşuna basıldı"},
    Translation{"Calibrating: keep your eyes open", "Ayarlanıyor: gözlerinizi açık tutun"},
    Translation{"Scrolling: {}", "Kaydırılıyor: {}"},
    Translation{"Ready", "Hazır"},
    Translation{"{} wink", "{} göz kırpma"},
    Translation{"{} winks", "{} göz kırpma"},
    Translation{"{}: {}", "{}: {}"},
    Translation{"Wink {} times to resume", "Devam etmek için {} kez göz kırpın"},
    Translation{"Setup: keep your eyes open", "Kurulum: gözlerinizi açık tutun"},
    Translation{"Then wink {} times as you would to scroll",
                "Sonra kaydırırken yapacağınız gibi {} kez göz kırpın"},
    Translation{"Setup: look at the bottom", "Kurulum: ekranın altına bakın"},
    Translation{"Read the last line on your screen", "Ekranınızdaki son satırı okuyun"},
    Translation{"Setup: wink {} times", "Kurulum: {} kez göz kırpın"},
    Translation{"Setup: {} of {} winks", "Kurulum: {}/{} göz kırpma"},
    Translation{"Wink as you would to scroll", "Kaydırırken yapacağınız gibi göz kırpın"},
    Translation{"Turn on a light in front of you", "Önünüzde bir ışık açın"},
    Translation{"Bright light behind you: close the blinds", "Arkanızda parlak ışık var: perdeleri kapatın"},
    Translation{"Too dark to see your face", "Yüzünüzü görmek için çok karanlık"},
    Translation{"No face in view", "Görüntüde yüz yok"},
    Translation{"Sit facing the camera", "Kameraya dönük oturun"},
    Translation{"Starting", "Başlatılıyor"},
    Translation{"Loading the face models", "Yüz modelleri yükleniyor"},
    Translation{"Waiting for camera {}", "{} numaralı kamera bekleniyor"},
    Translation{"Close other apps that use the camera", "Kamerayı kullanan diğer uygulamaları kapatın"},
    Translation{"Settings updated", "Ayarlar güncellendi"},
    Translation{"Recording the eyes. Press R to stop.", "Gözler kaydediliyor. Durdurmak için R'ye basın."},
    Translation{"Saved {} next to settings.yml", "{} settings.yml dosyasının yanına kaydedildi"},
    Translation{"Click the window that should get the keys", "Tuşların gideceği pencereye tıklayın"},
    Translation{"Setup done, settings saved", "Kurulum bitti, ayarlar kaydedildi"},
    Translation{"Setup saw no winks. Press S to run it again",
                "Kurulum göz kırpma görmedi. Yeniden başlatmak için S'ye basın"},

    // The settings, in the preview and in the window on Windows
    Translation{"Settings", "Ayarlar"},
    Translation{"Arrows change, Enter saves, Esc cancels",
                "Oklar değiştirir, Enter kaydeder, Esc iptal eder"},
    Translation{"on", "açık"},
    Translation{"off", "kapalı"},
    Translation{"{} ms", "{} ms"},
    Translation{"Automatic", "Otomatik"},
    Translation{"Run setup", "Kurulumu başlat"},
    Translation{"Scroll down winks", "Aşağı kaydırma kırpması"},
    Translation{"Scroll up winks", "Yukarı kaydırma kırpması"},
    Translation{"Pause winks", "Duraklatma kırpması"},
    Translation{"Auto-scroll winks", "Otomatik kaydırma kırpması"},
    Translation{"Wink gap", "Sayma gecikmesi"},
    Translation{"Longest wink", "En uzun göz kırpma"},
    Translation{"Count blinks", "Çift göz kırpmayı say"},
    Translation{"Shortest blink", "En kısa çift göz kırpma"},
    Translation{"Key 1 winks", "Tuş 1 kırpması"},
    Translation{"Key 1", "Tuş 1"},
    Translation{"Key 2 winks", "Tuş 2 kırpması"},
    Translation{"Key 2", "Tuş 2"},
    Translation{"Key 3 winks", "Tuş 3 kırpması"},
    Translation{"Key 3", "Tuş 3"},
    Translation{"Language", "Dil"},
    Translation{"Camera", "Kamera"},
    Translation{"Preview width", "Önizleme genişliği"},
    Translation{"Compact preview", "Kompakt önizleme"},
    Translation{"Always on top", "Her zaman üstte"},
    Translation{"Start at sign-in", "Oturum açılınca başlat"},
    Translation{"Scroll notches", "Kaydırma adımı"},
    Translation{"Scroll by page", "Sayfa sayfa kaydır"},
    Translation{"Auto-scroll interval", "Otomatik kaydırma aralığı"},
    Translation{"Smooth auto-scroll", "Yumuşak otomatik kaydırma"},
    Translation{"Eye close ratio", "Göz kapanma oranı"},
    Translation{"Eye open ratio", "Göz açılma oranı"},
    Translation{"Show eye openness", "Göz açıklığını göster"},

    // The settings window on Windows
    Translation{"LiberoScroller settings", "LiberoScroller ayarları"},
    Translation{"Winks", "Göz kırpmalar"},
    Translation{"Wink gap (ms)", "Sayma gecikmesi (ms)"},
    Translation{"Longest wink (ms)", "En uzun göz kırpma (ms)"},
    Translation{"Shortest blink (ms)", "En kısa çift göz kırpma (ms)"},
    Translation{"General", "Genel"},
    Translation{"Scrolling", "Kaydırma"},
    Translation{"Auto-scroll interval (ms)", "Otomatik kaydırma aralığı (ms)"},
    Translation{"Eyes", "Gözler"},
    Translation{"Keys", "Tuşlar"},
    Translation{"winks press", "kırpmada bas"},
    Translation{"Leave a key empty to press nothing.", "Boş bırakılan tuşa basılmaz."},
    Translation{"The setup fits the winks and eye ratios to how you wink.",
                "Kurulum, kırpma ayarlarını ve göz oranlarını size göre ayarlar."},
    Translation{"Save", "Kaydet"},
    Translation{"Cancel", "İptal"},
};

} // namespace

std::span<const Translation> turkish()
{
    return kTexts;
}

} // namespace libero
