"""Makes player names fit for the game: its font doesn't have every letter."""
import unicodedata

# The letters and quotes in the game's font, apart from the plain ones.
RANGES = ((0xA1, 0xA5), (0xBF, 0xCF), (0xD1, 0xD6), (0xD9, 0xDD), (0xDF, 0xEF), (0xF1, 0xF6), (0xF9, 0xFD), (0xFF, 0x10F), (0x112, 0x117),
          (0x11A, 0x125), (0x128, 0x130), (0x134, 0x134), (0x136, 0x140), (0x143, 0x149), (0x14C, 0x165), (0x168, 0x17E), (0x2018, 0x201F),
          (0x2026, 0x2026), (0x2122, 0x2122))
OTHERS = {"\"": "'", "\u0141": "L", "\u0142": "l", "\u0110": "D", "\u0111": "d", "\u0126": "H", "\u0127": "h", "\u0131": "i",
          "\u00d8": "O", "\u00f8": "o", "\u00d0": "D", "\u00f0": "d", "\u00de": "Th", "\u00fe": "th", "\u2013": "-", "\u2014": "-"}


def in_font(char: str) -> bool:
    return " " <= char <= "~" or any(first <= ord(char) <= last for first, last in RANGES)


def name_for_game(name: str) -> str:
    """The name in letters that the game can show, or nothing if it has other letters. Emoji and other symbols are left out."""
    result = ""
    for char in unicodedata.normalize("NFC", name):
        char = OTHERS.get(char, char)
        if not all(map(in_font, char)):
            plain = "".join(c for c in unicodedata.normalize("NFKD", char) if in_font(c))
            if not plain and char.isalnum():
                return ""
            char = plain or " "
        result += char
    return " ".join(result.split())
