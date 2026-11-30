"""Song library metadata (lists A-G of docs/leerschema.md) and the rights status.

Status values: 'vrij' (may ship), 'onzeker' (not shipped until checked by a human),
'beschermd' (licence needed). This is NOT legal advice (see the document).
Only songs that are 'vrij' AND have a melody version are marked `levert_mee`.
"""
import re
import unicodedata


def slugify(title):
    t = unicodedata.normalize("NFKD", title).encode("ascii", "ignore").decode()
    t = re.sub(r"[^a-zA-Z0-9]+", "-", t.lower()).strip("-")
    return t


def derive_status(rights_text):
    """Map the rights column of the document to a status. Conservative: doubt = onzeker."""
    r = rights_text.lower()
    if "beschermd" in r or "licentie nodig" in r:
        return "beschermd"
    if ("controleren" in r or "onzeker" in r or "waarschijnlijk" in r or "naar verwachting" in r
            or "bekende arrangementen" in r or "auteur controleren" in r):
        return "onzeker"
    if r.startswith("vrij") or r.startswith("traditioneel"):
        return "vrij"
    return "onzeker"


# (lijst, titel, rechten volgens document, richtniveau, soort)
RAW = [
    # Lijst A: Vlaamse en Nederlandse kinderliedjes
    ("A", "Ik zag twee beren (broodjes smeren)", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Alle eendjes zwemmen in het water", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Altijd is Kortjakje ziek", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Klein klein kleutertje", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "In Holland staat een huis", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Er zaten zeven kikkertjes", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Een haantje en een hennetje", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Hop, hop, hop, paardje in galop", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Groen is gras", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Een, twee, kopje thee", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Groene zwanen, witte zwanen", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Slaap, kindje, slaap", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Twee violen en een bas", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Drie kleine kleutertjes", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Schuitje varen, theetje drinken", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Rijden, rijden, rossen (in een wagentje)", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Zevensprong", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Visje, visje in het water", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "We maken een kringetje", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Boer, wat zeg je van mijn kippen", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Drie maal drie is negen", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Klein vogelijn", "Traditioneel, controleren", 6, "kinderlied"),
    ("A", "Het alfabetlied (op de melodie van Twinkle Twinkle)", "Melodie vrij, tekst controleren", 6, "kinderlied"),
    ("A", "Berend Botje", "Traditioneel, controleren", 8, "kinderlied"),
    ("A", "Drie schuintamboers", "Traditioneel, controleren", 9, "kinderlied"),
    ("A", "In de maneschijn", "Traditioneel, controleren", 9, "kinderlied"),
    ("A", "In Den Haag daar woont een graaf", "Traditioneel, controleren", 9, "kinderlied"),
    ("A", "Op een grote paddestoel", "Onzeker (bekende auteur of bewerking mogelijk)", 6, "kinderlied"),
    ("A", "De wielen van de bus", "Onzeker", 6, "kinderlied"),
    ("A", "Vijf kleine eendjes", "Onzeker", 6, "kinderlied"),
    ("A", "Hoofd, schouders, knie en teen", "Onzeker", 6, "kinderlied"),
    ("A", "Wij kikkertjes", "Onzeker", 6, "kinderlied"),
    # Lijst B: Sinterklaas en kerst
    ("B", "Sinterklaas kapoentje", "Traditioneel, controleren", 6, "sinterklaas"),
    ("B", "Hoor de wind waait", "Traditioneel, controleren", 6, "sinterklaas"),
    ("B", "Sinterklaasje, bonne bonne bonne", "Traditioneel, controleren", 6, "sinterklaas"),
    ("B", "Wie komt er alle jaren", "Traditioneel, controleren", 6, "sinterklaas"),
    ("B", "Oh kom er eens kijken", "Traditioneel, controleren", 6, "sinterklaas"),
    ("B", "Daar wordt aan de deur geklopt", "Traditioneel, controleren", 6, "sinterklaas"),
    ("B", "Hij komt, hij komt", "Traditioneel, controleren", 6, "sinterklaas"),
    ("B", "Zie ginds komt de stoomboot", "Oud, auteur controleren", 8, "sinterklaas"),
    ("B", "Sinterklaas, goed heiligman", "Traditioneel, controleren", 8, "sinterklaas"),
    ("B", "Hoor wie klopt daar, kinderen", "Traditioneel, controleren", 8, "sinterklaas"),
    ("B", "De zak van Sinterklaas", "Onzeker", 8, "sinterklaas"),
    ("B", "O dennenboom", "Traditioneel, controleren", 9, "kerst"),
    ("B", "Kling klokje klingelingeling", "Onzeker", 9, "kerst"),
    ("B", "Midden in de winternacht", "Onzeker", 10, "kerst"),
    ("B", "Jingle Bells (strofe en refrein)", "Vrij (James Pierpont overleed in 1893)", 10, "kerst"),
    ("B", "Deck the Halls", "Traditioneel (Wels)", 10, "kerst"),
    ("B", "O Come All Ye Faithful", "Traditioneel", 11, "kerst"),
    ("B", "Joy to the World", "Vrij (Handel en Mason overleden voor 1900)", 12, "kerst"),
    ("B", "Stille nacht (Silent Night)", "Vrij (Franz Gruber overleed in 1863)", 13, "kerst"),
    ("B", "We Wish You a Merry Christmas", "Traditioneel", 13, "kerst"),
    # Lijst C: Vlaamse en Belgische liederen
    ("C", "De Vlaamse Leeuw (Het Lied der Vlamingen)",
     "Waarschijnlijk vrij (componist Karel Miry overleed in 1889), controleren", 12, "volkslied"),
    ("C", "De Brabanconne (Belgisch volkslied)",
     "Waarschijnlijk vrij (componist Campenhout overleed in 1848), controleren", 12, "volkslied"),
    ("C", "Ik zag Cecilia komen", "Traditioneel, controleren", 9, "volkslied"),
    ("C", "Heer Halewijn", "Traditioneel, controleren", 9, "volkslied"),
    # Lijst D: internationale kinder- en volksliedjes
    ("D", "Hot Cross Buns", "Traditioneel", 3, "kinderlied"),
    ("D", "Au clair de la lune", "Traditioneel", 3, "kinderlied"),
    ("D", "Mary Had a Little Lamb", "Traditioneel", 4, "kinderlied"),
    ("D", "Jingle Bells (refrein)", "Vrij", 4, "kerst"),
    ("D", "Oh When the Saints Go Marching In (eerste regels)", "Traditioneel", 5, "traditional"),
    ("D", "Ode to Joy", "Vrij (Beethoven)", 5, "klassiek"),
    ("D", "Lightly Row", "Traditioneel", 5, "kinderlied"),
    ("D", "Frere Jacques / Broeder Jacob", "Traditioneel", 5, "kinderlied"),
    ("D", "Twinkle Twinkle / Ah vous dirai-je, maman", "Traditioneel", 6, "kinderlied"),
    ("D", "London Bridge Is Falling Down", "Traditioneel", 6, "kinderlied"),
    ("D", "Old MacDonald Had a Farm", "Traditioneel", 6, "kinderlied"),
    ("D", "Oh Susanna", "Vrij (Stephen Foster overleed in 1864)", 6, "traditional"),
    ("D", "Camptown Races", "Vrij (Stephen Foster)", 6, "traditional"),
    ("D", "Happy Birthday", "Vrij in de EU naar verwachting (auteurs overleden in 1916 en 1946), controleren", 9, "feest"),
    ("D", "Auld Lang Syne", "Vrij (Robert Burns overleed in 1796)", 9, "feest"),
    ("D", "Amazing Grace", "Traditioneel, vrij", 10, "traditional"),
    ("D", "Row, Row, Row Your Boat", "Traditioneel", 11, "kinderlied"),
    ("D", "Danny Boy (Londonderry Air)", "Vrij", 12, "traditional"),
    ("D", "Waltzing Matilda", "Vrij (Banjo Paterson overleed in 1941)", 12, "traditional"),
    ("D", "Greensleeves", "Traditioneel", 44, "traditional"),
    ("D", "House of the Rising Sun",
     "Traditioneel; bekende arrangementen zijn beschermd, eigen arrangement maken, controleren", 44, "traditional"),
    ("D", "Scarborough Fair",
     "Traditioneel; bekende arrangementen zijn beschermd, controleren", 45, "traditional"),
    # Lijst E: klassiek
    ("E", "Wiegenlied (Brahms)", "Vrij (overleed in 1897)", 11, "klassiek"),
    ("E", "Fur Elise, thema (Beethoven)", "Vrij", 16, "klassiek"),
    ("E", "Gymnopedie nr. 1 (Satie)", "Vrij (overleed in 1925)", 49, "klassiek"),
    ("E", "Chopin, Prelude op. 28 nr. 4 en nr. 20", "Vrij (overleed in 1849)", 52, "klassiek"),
    ("E", "Minuet in G (Petzold)", "Vrij", 54, "klassiek"),
    ("E", "Schumann, Frohlicher Landmann", "Vrij (overleed in 1856)", 54, "klassiek"),
    ("E", "Tsjaikovski, Oud Frans liedje (Album voor de jeugd)", "Vrij (overleed in 1893)", 54, "klassiek"),
    ("E", "Prelude in C (Bach, BWV 846)", "Vrij", 55, "klassiek"),
    ("E", "Canon in D (Pachelbel)", "Vrij", 55, "klassiek"),
    ("E", "Eine kleine Nachtmusik (Mozart)", "Vrij", 56, "klassiek"),
    ("E", "Sonatine opus 36 nr. 1 (Clementi)", "Vrij (overleed in 1832)", 56, "klassiek"),
    ("E", "Maanlichtsonate, eerste deel (Beethoven)", "Vrij", 58, "klassiek"),
    ("E", "Ah vous dirai-je, maman, variaties (Mozart)", "Vrij", 58, "klassiek"),
    ("E", "Clair de lune (Debussy)", "Vrij (overleed in 1918)", 61, "klassiek"),
    # Lijst F: feest en verjaardag
    ("F", "Lang zal hij (zij) leven", "Traditioneel, controleren", 6, "feest"),
    ("F", "Hieperdepiep hoera", "Traditioneel, controleren", 6, "feest"),
    # Lijst G: pop en Vlaamse klassiekers (alleen wensenlijst, licentie nodig)
    ("G", "Anne (Clouseau)", "Beschermd, licentie nodig", None, "pop"),
    ("G", "Eva (Will Tura)", "Beschermd, licentie nodig", None, "pop"),
    ("G", "Ne me quitte pas (Jacques Brel)", "Beschermd, licentie nodig", None, "pop"),
    ("G", "Mia (Gorki)", "Beschermd, licentie nodig", None, "pop"),
    ("G", "Alle kleuren (K3)", "Beschermd, licentie nodig", None, "pop"),
]

# Songs from the document that are not in lists A-G (own exercises / extra).
OWN = [
    ("eigen", "Ritme-raadspel", "Eigen stukje (CC BY 4.0)", 1, "oefenstuk", "vrij"),
    ("eigen", "Regendruppels", "Eigen stukje (CC BY 4.0)", 2, "oefenstuk", "vrij"),
    ("eigen", "Echo (stukje)", "Eigen stukje (CC BY 4.0)", 2, "oefenstuk", "vrij"),
]

# Aliases: id used by the melody data -> list title it belongs to.
ALIASES = {
    "hot-cross-buns": "Hot Cross Buns",
    "au-clair-de-la-lune": "Au clair de la lune",
    "mary-had-a-little-lamb": "Mary Had a Little Lamb",
    "jingle-bells-refrein": "Jingle Bells (refrein)",
    "ode-to-joy": "Ode to Joy",
    "lightly-row": "Lightly Row",
    "frere-jacques": "Frere Jacques / Broeder Jacob",
    "frere-jacques-deel-1": "Frere Jacques / Broeder Jacob",
    "twinkle-twinkle": "Twinkle Twinkle / Ah vous dirai-je, maman",
    "alle-eendjes": "Alle eendjes zwemmen in het water",
    "happy-birthday": "Happy Birthday",
    "joy-to-the-world-regel-1": "Joy to the World",
    "fur-elise-thema": "Fur Elise, thema (Beethoven)",
    "ritme-raadspel": "Ritme-raadspel",
    "regendruppels": "Regendruppels",
    "echo-stukje": "Echo (stukje)",
}


def build_library(version_index, technique=()):
    """Return the list of song records.

    version_index: {song_id: [version dicts]} describing the melody versions that exist.
    """
    by_title = {}
    for lijst, titel, rechten, niveau, soort in RAW:
        by_title[titel] = dict(
            id=slugify(titel), titel=titel, soort=soort, lijst=lijst, bron="traditioneel of publiek domein, zie rechten",
            rechten_tekst=rechten, status=derive_status(rechten), richtniveau=niveau,
            componist="onbekend", overleden=None, arrangement="eigen arrangement",
            gecontroleerd_door=None, gecontroleerd_op=None)
    for lijst, titel, rechten, niveau, soort, status in OWN:
        by_title[titel] = dict(
            id=slugify(titel), titel=titel, soort=soort, lijst=lijst, bron="eigen werk",
            rechten_tekst=rechten, status=status, richtniveau=niveau, componist="PianoBooster Leerroute",
            overleden=None, arrangement="eigen werk", gecontroleerd_door=None, gecontroleerd_op=None)
    for sid, title, level in technique:
        by_title["technique:" + sid] = dict(
            id=sid, titel=title, soort="techniek", lijst="eigen", bron="eigen oefening uit docs/leerschema.md",
            rechten_tekst="Eigen werk (CC BY 4.0), opgebouwd uit noten en vingerzettingen van het document",
            status="vrij", richtniveau=level, componist="PianoBooster Leerroute", overleden=None,
            arrangement="eigen werk", gecontroleerd_door=None, gecontroleerd_op=None)
    songs = {}
    for song in by_title.values():
        songs[song["id"]] = song
    # Re-key songs that have melody data under the id the melody uses.
    for alias, title in ALIASES.items():
        base = by_title[title]
        rec = dict(base)
        rec["id"] = alias
        songs[alias] = rec
        if base["id"] in songs and base["id"] != alias and base["id"] not in version_index:
            # the list entry is replaced by the aliased one only if it has versions
            if alias in version_index:
                songs.pop(base["id"], None)
    out = []
    for sid in sorted(songs):
        rec = dict(songs[sid])
        rec["versies"] = version_index.get(sid, [])
        rec["levert_mee"] = rec["status"] == "vrij" and bool(rec["versies"])
        out.append(rec)
    return out
