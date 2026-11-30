"""Adds the Dutch and French translations of the learning route texts to translations/*.ts.

Usage:  python tools/add_translations.py <lupdate-output.ts>

`lupdate src/GuiCourseDialog.cpp src/GuiLightsDialog.cpp src/QtWindow.cpp src/QtWindow.h -ts new.ts -noobsolete`
extracts the texts; this script copies only the messages that the language file does not have yet and fills
in the translation below. Existing translations are never touched (no bulk rewrite of the .ts files).
Messages without a translation here are added as 'unfinished'.
"""
import re
import sys
import xml.etree.ElementTree as ET

NL = {
    "Learning Route": "Leerroute",
    "New profile...": "Nieuw profiel...",
    "Continue": "Doorgaan",
    "Level": "Level",
    "Stars": "Sterren",
    "Quick route": "Snelle route",
    "Practice route": "Oefenroute",
    "Play": "Speel",
    "Who is playing?": "Wie speelt er?",
    "The learning route content was not found. Set the PB_CONTENT_DIR environment variable to the content folder, or install the content next to the program.":
        "De inhoud van de leerroute is niet gevonden. Stel de omgevingsvariabele PB_CONTENT_DIR in op de map 'content', of installeer de inhoud naast het programma.",
    "The learning route could not be opened:\n%1": "De leerroute kon niet geopend worden:\n%1",
    "The music file was not found.": "Het muziekbestand is niet gevonden.",
    "There is no music for this exercise yet.": "Voor deze oefening is nog geen muziek.",
    "This song is still being checked and is not available yet.": "Dit liedje wordt nog gecontroleerd en is nog niet beschikbaar.",
    "Well done!": "Goed gedaan!",
    "Good job!": "Goed zo!",
    "Nice try!": "Mooi geprobeerd!",
    "Let's practise this a bit more.": "Laten we dit nog even oefenen.",
    "You finished this level!": "Je hebt dit level af!",
    "You earned a star for this part.": "Je hebt een ster verdiend voor dit deel.",
    "Let's take the practice route for a while. Small steps work!": "We nemen een tijdje de oefenroute. Kleine stapjes werken!",
    "You are doing great: back to the quick route.": "Het gaat super: terug naar de snelle route.",
    "You can skip this part and come back to it later if you like.": "Je kunt dit deel overslaan en er later op terugkomen als je wilt.",
    "Let's try this one more time, a little slower.": "We proberen dit nog eens, iets trager.",
    "On to the next one!": "Op naar de volgende!",
    "Next": "Volgende",
    "Play again": "Nog eens spelen",
    "Try again": "Opnieuw proberen",
    "Stop for now": "Voor nu stoppen",
    "Stars: %1": "Sterren: %1",
    "New profile": "Nieuw profiel",
    "Name or nickname:": "Naam of bijnaam:",
    "Child": "Kind",
    "Adult (beginner)": "Volwassene (beginner)",
    "Returning player": "Terugkeerder",
    "Profile type:": "Soort profiel:",
    "Phase %1: %2": "Fase %1: %2",
    "Choose a level.": "Kies een level.",
    "The music for this level is still being written.": "De muziek voor dit level wordt nog geschreven.",
    "Choose an exercise first.": "Kies eerst een oefening.",
    "Shall we start with a short warm-up game? It takes a few minutes.": "Zullen we beginnen met een kort opwarmspelletje? Het duurt enkele minuten.",
    "Yes, let's go": "Ja, vooruit",
    "Skip it today": "Vandaag overslaan",
    "There is nothing to continue yet.": "Er is nog niets om mee verder te gaan.",
    "Keyboard Lights": "Lichtgevende toetsen",
    "Light up the keys I have to play": "Laat de toetsen oplichten die ik moet spelen",
    'Only the keys of the hand you selected (left, right or both) light up. Press "Test the lights": the keys should light up one by one. If nothing happens, check that your keyboard supports lights and try another MIDI channel.':
        'Alleen de toetsen van de gekozen hand (links, rechts of beide) lichten op. Druk op "Test de lichten": de toetsen moeten een voor een oplichten. Gebeurt er niets, controleer dan of je toetsenbord lichten ondersteunt en probeer een ander MIDI-kanaal.',
    "Test the lights": "Test de lichten",
    "MIDI channel (1 to 16)": "MIDI-kanaal (1 tot 16)",
    "The program was started with --lights or --no-lights; that choice is used until the next start.":
        "Het programma is gestart met --lights of --no-lights; die keuze geldt tot de volgende start.",
    "&Learning Route ...": "&Leerroute ...",
    "Levels, stars and exercises of the learning route": "Levels, sterren en oefeningen van de leerroute",
    "&Metronome": "&Metronoom",
    "Play a click on every beat": "Speel een tik op elke tel",
    "Keyboard &Lights ...": "&Lichtgevende toetsen ...",
    "Light up the keys you have to play": "Laat de toetsen oplichten die je moet spelen",
    "&Learn": "&Leren",
    "Great warm-up! Let's go on.": "Mooie opwarming! We gaan verder.",
    "Nice! One short extra exercise first, then we continue.": "Mooi! Eerst nog één korte extra oefening, dan gaan we verder.",
    "Let's practise this a bit more before we continue.": "Laten we dit nog even oefenen voor we verder gaan.",
}

FR = {
    "Learning Route": "Parcours d'apprentissage",
    "New profile...": "Nouveau profil...",
    "Continue": "Continuer",
    "Level": "Niveau",
    "Stars": "Étoiles",
    "Quick route": "Parcours rapide",
    "Practice route": "Parcours d'entraînement",
    "Play": "Jouer",
    "Who is playing?": "Qui joue ?",
    "The learning route content was not found. Set the PB_CONTENT_DIR environment variable to the content folder, or install the content next to the program.":
        "Le contenu du parcours est introuvable. Définissez la variable d'environnement PB_CONTENT_DIR sur le dossier « content » ou installez le contenu à côté du programme.",
    "The learning route could not be opened:\n%1": "Le parcours n'a pas pu être ouvert :\n%1",
    "The music file was not found.": "Le fichier de musique est introuvable.",
    "There is no music for this exercise yet.": "Il n'y a pas encore de musique pour cet exercice.",
    "This song is still being checked and is not available yet.": "Ce morceau est encore en cours de vérification et n'est pas encore disponible.",
    "Well done!": "Bravo !",
    "Good job!": "Bien joué !",
    "Nice try!": "Bel essai !",
    "Let's practise this a bit more.": "Entraînons-nous encore un peu.",
    "You finished this level!": "Tu as terminé ce niveau !",
    "You earned a star for this part.": "Tu as gagné une étoile pour cette partie.",
    "Let's take the practice route for a while. Small steps work!": "Prenons le parcours d'entraînement un moment. Les petits pas fonctionnent !",
    "You are doing great: back to the quick route.": "Ça va très bien : retour au parcours rapide.",
    "You can skip this part and come back to it later if you like.": "Tu peux passer cette partie et y revenir plus tard si tu veux.",
    "Let's try this one more time, a little slower.": "Essayons encore une fois, un peu plus lentement.",
    "On to the next one!": "Passons à la suivante !",
    "Next": "Suivant",
    "Play again": "Rejouer",
    "Try again": "Réessayer",
    "Stop for now": "Arrêter pour l'instant",
    "Stars: %1": "Étoiles : %1",
    "New profile": "Nouveau profil",
    "Name or nickname:": "Nom ou surnom :",
    "Child": "Enfant",
    "Adult (beginner)": "Adulte (débutant)",
    "Returning player": "Joueur de retour",
    "Profile type:": "Type de profil :",
    "Phase %1: %2": "Phase %1 : %2",
    "Choose a level.": "Choisis un niveau.",
    "The music for this level is still being written.": "La musique de ce niveau est encore en cours d'écriture.",
    "Choose an exercise first.": "Choisis d'abord un exercice.",
    "Shall we start with a short warm-up game? It takes a few minutes.": "On commence par un petit jeu d'échauffement ? Cela prend quelques minutes.",
    "Yes, let's go": "Oui, allons-y",
    "Skip it today": "Passer aujourd'hui",
    "There is nothing to continue yet.": "Il n'y a encore rien à poursuivre.",
    "Keyboard Lights": "Touches lumineuses",
    "Light up the keys I have to play": "Allumer les touches que je dois jouer",
    'Only the keys of the hand you selected (left, right or both) light up. Press "Test the lights": the keys should light up one by one. If nothing happens, check that your keyboard supports lights and try another MIDI channel.':
        "Seules les touches de la main choisie (gauche, droite ou les deux) s'allument. Appuyez sur « Tester les lumières » : les touches doivent s'allumer une à une. Si rien ne se passe, vérifiez que votre clavier gère les lumières et essayez un autre canal MIDI.",
    "Test the lights": "Tester les lumières",
    "MIDI channel (1 to 16)": "Canal MIDI (1 à 16)",
    "The program was started with --lights or --no-lights; that choice is used until the next start.":
        "Le programme a été lancé avec --lights ou --no-lights ; ce choix vaut jusqu'au prochain démarrage.",
    "&Learning Route ...": "&Parcours d'apprentissage ...",
    "Levels, stars and exercises of the learning route": "Niveaux, étoiles et exercices du parcours d'apprentissage",
    "&Metronome": "&Métronome",
    "Play a click on every beat": "Jouer un clic à chaque temps",
    "Keyboard &Lights ...": "&Touches lumineuses ...",
    "Light up the keys you have to play": "Allumer les touches que vous devez jouer",
    "&Learn": "&Apprendre",
    "Great warm-up! Let's go on.": "Bel échauffement ! On continue.",
    "Nice! One short extra exercise first, then we continue.": "Bien ! D'abord un court exercice supplémentaire, puis on continue.",
    "Let's practise this a bit more before we continue.": "Entraînons-nous encore un peu avant de continuer.",
}


def _esc(text):
    return text.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def _message(src, translation, location):
    loc = ""
    if location:
        loc = '        <location filename="%s" line="%s"/>\n' % location
    if translation is None:
        tr = '<translation type="unfinished"></translation>'
    else:
        tr = "<translation>%s</translation>" % _esc(translation)
    return "    <message>\n%s        <source>%s</source>\n        %s\n    </message>\n" % (loc, _esc(src), tr)


def merge(extracted_path, ts_path, table):
    """Insert the missing messages as text, so that the rest of the file stays byte for byte the same."""
    new_root = ET.parse(extracted_path).getroot()
    with open(ts_path, "rb") as fh:
        raw = fh.read().decode("utf-8")
    crlf = "\r\n" in raw
    text = raw.replace("\r\n", "\n")
    existing_root = ET.fromstring(text.encode("utf-8"))
    have = {(c.findtext("name"), m.findtext("source")) for c in existing_root.findall("context")
            for m in c.findall("message")}
    context_names = {c.findtext("name") for c in existing_root.findall("context")}
    added = 0
    for c in new_root.findall("context"):
        name = c.findtext("name")
        block = ""
        for m in c.findall("message"):
            src = m.findtext("source")
            if (name, src) in have or src.startswith("Copyright(c)"):
                continue
            loc = m.find("location")
            location = None
            if loc is not None:  # the .ts files point from translations/ to ../src
                fname = loc.get("filename").replace("\\", "/")
                location = ("../src/" + fname.split("/src/")[-1] if "/src/" in fname else fname, loc.get("line"))
            block += _message(src, table.get(src), location)
            added += 1
        if not block:
            continue
        if name in context_names:
            start = text.index("<name>%s</name>" % name)
            end = text.index("</context>", start)
            text = text[:end] + block + text[end:]
        else:
            text = text.replace("</TS>", "<context>\n    <name>%s</name>\n%s</context>\n</TS>" % (name, block))
    if crlf:
        text = text.replace("\n", "\r\n")
    with open(ts_path, "wb") as fh:
        fh.write(text.encode("utf-8"))
    return added


if __name__ == "__main__":
    import os
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import translations_more as more
    extracted = sys.argv[1]
    for lang, table in (("nl", {**NL, **more.NL}), ("fr", {**FR, **more.FR})):
        print(lang, merge(extracted, "translations/pianobooster_%s.ts" % lang, table), "messages added")
