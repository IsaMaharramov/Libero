#include "core/translations/translations.hpp"

#include <array>

namespace libero
{
namespace
{

constexpr std::array kTexts{
    // The preview
    Translation{"{} s", "{} s"},
    Translation{"{} per page", "{} par page"},
    Translation{"{} per notch", "{} par cran"},
    Translation{"scroll down", "descendre"},
    Translation{"scroll up", "monter"},
    Translation{"resume", "reprendre"},
    Translation{"pause", "pause"},
    Translation{"stop", "arrêter"},
    Translation{"auto-scroll", "défilement auto"},
    Translation{"faster", "plus vite"},
    Translation{"slower", "moins vite"},
    Translation{"press {}", "appuyer sur {}"},
    Translation{"down", "bas"},
    Translation{"up", "haut"},
    Translation{"Scrolled down", "Défilé vers le bas"},
    Translation{"Scrolled up", "Défilé vers le haut"},
    Translation{"Paused", "En pause"},
    Translation{"Resumed", "Reprise"},
    Translation{"Stopped scrolling", "Défilement arrêté"},
    Translation{"Faster: {}", "Plus vite : {}"},
    Translation{"Slower: {}", "Moins vite : {}"},
    Translation{"Pressed {}", "Appui sur {}"},
    Translation{"Calibrating: keep your eyes open", "Calibrage : gardez les yeux ouverts"},
    Translation{"Scrolling: {}", "Défilement : {}"},
    Translation{"Ready", "Prêt"},
    Translation{"{} wink", "{} clin d'œil"},
    Translation{"{} winks", "{} clins d'œil"},
    Translation{"{}: {}", "{} : {}"},
    Translation{"Wink {} times to resume", "Faites {} clins d'œil pour reprendre"},
    Translation{"Setup: keep your eyes open", "Réglage : gardez les yeux ouverts"},
    Translation{"Then wink {} times as you would to scroll", "Puis faites {} clins d'œil comme pour défiler"},
    Translation{"Setup: look at the bottom", "Réglage : regardez en bas"},
    Translation{"Read the last line on your screen", "Lisez la dernière ligne de l'écran"},
    Translation{"Setup: wink {} times", "Réglage : faites {} clins d'œil"},
    Translation{"Setup: {} of {} winks", "Réglage : clin d'œil {} sur {}"},
    Translation{"Wink as you would to scroll", "Faites des clins d'œil comme pour défiler"},
    Translation{"Turn on a light in front of you", "Allumez une lumière devant vous"},
    Translation{"Bright light behind you: close the blinds",
                "Lumière vive derrière vous : fermez les stores"},
    Translation{"Too dark to see your face", "Trop sombre pour voir votre visage"},
    Translation{"No face in view", "Aucun visage en vue"},
    Translation{"Sit facing the camera", "Placez-vous face à la caméra"},
    Translation{"Starting", "Démarrage"},
    Translation{"Loading the face models", "Chargement des modèles du visage"},
    Translation{"Waiting for camera {}", "En attente de la caméra {}"},
    Translation{"Close other apps that use the camera",
                "Fermez les autres applications qui utilisent la caméra"},
    Translation{"Settings updated", "Paramètres mis à jour"},
    Translation{"Recording the eyes. Press R to stop.", "Enregistrement des yeux. R pour arrêter."},
    Translation{"Saved {} next to settings.yml", "{} enregistré à côté de settings.yml"},
    Translation{"Setup done, settings saved", "Réglage terminé, paramètres enregistrés"},
    Translation{"Setup saw no winks. Press S to run it again",
                "Le réglage n'a vu aucun clin d'œil. Appuyez sur S pour le relancer"},

    // The settings, in the preview and in the window on Windows
    Translation{"Settings", "Paramètres"},
    Translation{"Arrows change, Enter saves, Esc cancels",
                "Flèches : modifier, Entrée : enregistrer, Échap : annuler"},
    Translation{"on", "oui"},
    Translation{"off", "non"},
    Translation{"{} ms", "{} ms"},
    Translation{"Automatic", "Automatique"},
    Translation{"Run setup", "Lancer le réglage"},
    Translation{"Scroll down winks", "Clins d'œil pour descendre"},
    Translation{"Scroll up winks", "Clins d'œil pour monter"},
    Translation{"Pause winks", "Clins d'œil pour la pause"},
    Translation{"Auto-scroll winks", "Clins d'œil : défilement auto"},
    Translation{"Wink gap", "Délai de comptage"},
    Translation{"Longest wink", "Clin d'œil le plus long"},
    Translation{"Count blinks", "Compter les clignements"},
    Translation{"Shortest blink", "Clignement le plus court"},
    Translation{"Key 1 winks", "Clins d'œil pour la touche 1"},
    Translation{"Key 1", "Touche 1"},
    Translation{"Key 2 winks", "Clins d'œil pour la touche 2"},
    Translation{"Key 2", "Touche 2"},
    Translation{"Key 3 winks", "Clins d'œil pour la touche 3"},
    Translation{"Key 3", "Touche 3"},
    Translation{"Language", "Langue"},
    Translation{"Camera", "Caméra"},
    Translation{"Preview width", "Largeur de l'aperçu"},
    Translation{"Compact preview", "Aperçu compact"},
    Translation{"Always on top", "Toujours au premier plan"},
    Translation{"Start at sign-in", "Lancer à l'ouverture de session"},
    Translation{"Scroll notches", "Crans par défilement"},
    Translation{"Scroll by page", "Défiler par page"},
    Translation{"Auto-scroll interval", "Délai du défilement auto"},
    Translation{"Smooth auto-scroll", "Défilement auto fluide"},
    Translation{"Eye close ratio", "Seuil d'œil fermé"},
    Translation{"Eye open ratio", "Seuil d'œil ouvert"},
    Translation{"Show eye openness", "Afficher l'ouverture des yeux"},

    // The settings window on Windows
    Translation{"LiberoScroller settings", "Paramètres de LiberoScroller"},
    Translation{"Winks", "Clins d'œil"},
    Translation{"Wink gap (ms)", "Délai de comptage (ms)"},
    Translation{"Longest wink (ms)", "Clin d'œil le plus long (ms)"},
    Translation{"Shortest blink (ms)", "Clignement le plus court (ms)"},
    Translation{"General", "Général"},
    Translation{"Scrolling", "Défilement"},
    Translation{"Auto-scroll interval (ms)", "Délai du défilement auto (ms)"},
    Translation{"Eyes", "Yeux"},
    Translation{"Keys", "Touches"},
    Translation{"winks press", "clins d'œil :"},
    Translation{"Leave a key empty to press nothing.", "Une touche vide n'appuie sur rien."},
    Translation{"The setup fits the winks and eye ratios to how you wink.",
                "Le réglage adapte les clins d'œil et les seuils à votre façon de cligner."},
    Translation{"Save", "Enregistrer"},
    Translation{"Cancel", "Annuler"},
};

} // namespace

std::span<const Translation> french()
{
    return kTexts;
}

} // namespace libero
