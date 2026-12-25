#include "core/translations/translations.hpp"

#include <array>

namespace libero
{
namespace
{

constexpr std::array kTexts{
    // The preview
    Translation{"{} s", "{} с"},
    Translation{"{} per page", "{} на страницу"},
    Translation{"{} per notch", "{} на шаг"},
    Translation{"scroll down", "прокрутить вниз"},
    Translation{"scroll up", "прокрутить вверх"},
    Translation{"resume", "продолжить"},
    Translation{"pause", "пауза"},
    Translation{"stop", "стоп"},
    Translation{"auto-scroll", "автопрокрутка"},
    Translation{"faster", "быстрее"},
    Translation{"slower", "медленнее"},
    Translation{"press {}", "нажать {}"},
    Translation{"down", "вниз"},
    Translation{"up", "вверх"},
    Translation{"Scrolled down", "Прокручено вниз"},
    Translation{"Scrolled up", "Прокручено вверх"},
    Translation{"Paused", "Пауза"},
    Translation{"Resumed", "Продолжено"},
    Translation{"Stopped scrolling", "Прокрутка остановлена"},
    Translation{"Faster: {}", "Быстрее: {}"},
    Translation{"Slower: {}", "Медленнее: {}"},
    Translation{"Pressed {}", "Нажато: {}"},
    Translation{"Calibrating: keep your eyes open", "Калибровка: держите глаза открытыми"},
    Translation{"Scrolling: {}", "Прокрутка: {}"},
    Translation{"Ready", "Готово"},
    Translation{"{} wink", "Подмигиваний: {}"},
    Translation{"{} winks", "Подмигиваний: {}"},
    Translation{"{}: {}", "{} → {}"},
    Translation{"Wink {} times to resume", "{} — продолжить"},
    Translation{"Setup: keep your eyes open", "Настройка: держите глаза открытыми"},
    Translation{"Then wink {} times as you would to scroll", "Затем подмигните {} раза, как для прокрутки"},
    Translation{"Setup: look at the bottom", "Настройка: посмотрите вниз экрана"},
    Translation{"Read the last line on your screen", "Прочитайте последнюю строку на экране"},
    Translation{"Setup: wink {} times", "Настройка: подмигните {} раза"},
    Translation{"Setup: {} of {} winks", "Настройка: подмигиваний {} из {}"},
    Translation{"Wink as you would to scroll", "Подмигивайте, как для прокрутки"},
    Translation{"Turn on a light in front of you", "Включите свет перед собой"},
    Translation{"Bright light behind you: close the blinds", "Яркий свет сзади: закройте шторы"},
    Translation{"Too dark to see your face", "Слишком темно, лица не видно"},
    Translation{"No face in view", "Лицо не видно"},
    Translation{"Sit facing the camera", "Сядьте лицом к камере"},
    Translation{"Starting", "Запуск"},
    Translation{"Loading the face models", "Загрузка моделей лица"},
    Translation{"Waiting for camera {}", "Ожидание камеры {}"},
    Translation{"Close other apps that use the camera", "Закройте другие программы, использующие камеру"},
    Translation{"Settings updated", "Параметры обновлены"},
    Translation{"Recording the eyes. Press R to stop.", "Запись глаз. Нажмите R, чтобы остановить."},
    Translation{"Saved {} next to settings.yml", "{} сохранён рядом с settings.yml"},
    Translation{"Click the window that should get the keys", "Щёлкните по окну, где нужны эти клавиши"},
    Translation{"Setup done, settings saved", "Настройка завершена, параметры сохранены"},
    Translation{"Setup saw no winks. Press S to run it again",
                "Подмигиваний не было. Нажмите S, чтобы повторить настройку"},

    // The settings, in the preview and in the window on Windows
    Translation{"Settings", "Параметры"},
    Translation{"Arrows change, Enter saves, Esc cancels", "Стрелки меняют, Enter сохраняет, Esc отменяет"},
    Translation{"on", "вкл"},
    Translation{"off", "выкл"},
    Translation{"{} ms", "{} мс"},
    Translation{"Automatic", "Автоматически"},
    Translation{"Run setup", "Запустить настройку"},
    Translation{"Scroll down winks", "Подмигиваний: вниз"},
    Translation{"Scroll up winks", "Подмигиваний: вверх"},
    Translation{"Pause winks", "Подмигиваний: пауза"},
    Translation{"Auto-scroll winks", "Подмигиваний: автопрокр."},
    Translation{"Wink gap", "Задержка счёта"},
    Translation{"Longest wink", "Предел подмигивания"},
    Translation{"Count blinks", "Считать моргания"},
    Translation{"Shortest blink", "Минимум моргания"},
    Translation{"Key 1 winks", "Подмигиваний: клавиша 1"},
    Translation{"Key 1", "Клавиша 1"},
    Translation{"Key 2 winks", "Подмигиваний: клавиша 2"},
    Translation{"Key 2", "Клавиша 2"},
    Translation{"Key 3 winks", "Подмигиваний: клавиша 3"},
    Translation{"Key 3", "Клавиша 3"},
    Translation{"Language", "Язык"},
    Translation{"Camera", "Камера"},
    Translation{"Preview width", "Ширина окна"},
    Translation{"Compact preview", "Компактное окно"},
    Translation{"Always on top", "Поверх других окон"},
    Translation{"Start at sign-in", "Запускать при входе"},
    Translation{"Scroll notches", "Шагов колеса"},
    Translation{"Scroll by page", "Прокручивать по страницам"},
    Translation{"Auto-scroll interval", "Шаг автопрокрутки"},
    Translation{"Smooth auto-scroll", "Плавная автопрокрутка"},
    Translation{"Eye close ratio", "Порог закрытия глаза"},
    Translation{"Eye open ratio", "Порог открытия глаза"},
    Translation{"Show eye openness", "Показывать открытость глаз"},

    // The settings window on Windows
    Translation{"LiberoScroller settings", "Параметры LiberoScroller"},
    Translation{"Winks", "Подмигивания"},
    Translation{"Wink gap (ms)", "Задержка счёта (мс)"},
    Translation{"Longest wink (ms)", "Предел подмигивания (мс)"},
    Translation{"Shortest blink (ms)", "Минимум моргания (мс)"},
    Translation{"General", "Общие"},
    Translation{"Scrolling", "Прокрутка"},
    Translation{"Auto-scroll interval (ms)", "Шаг автопрокрутки (мс)"},
    Translation{"Eyes", "Глаза"},
    Translation{"Keys", "Клавиши"},
    Translation{"winks press", "— нажать"},
    Translation{"Leave a key empty to press nothing.", "Пустое поле ничего не нажимает."},
    Translation{"The setup fits the winks and eye ratios to how you wink.",
                "Настройка подгоняет подмигивания и пороги глаз под вас."},
    Translation{"Save", "Сохранить"},
    Translation{"Cancel", "Отмена"},
};

} // namespace

std::span<const Translation> russian()
{
    return kTexts;
}

} // namespace libero
