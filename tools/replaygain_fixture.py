import argparse
import shutil
from pathlib import Path

TRACK_GAIN = "-7.25 dB"
TRACK_PEAK = "0.998000"
ALBUM_GAIN = "-6.10 dB"
ALBUM_PEAK = "1.000000"
VALUES = {
    "REPLAYGAIN_TRACK_GAIN": TRACK_GAIN,
    "REPLAYGAIN_TRACK_PEAK": TRACK_PEAK,
    "REPLAYGAIN_ALBUM_GAIN": ALBUM_GAIN,
    "REPLAYGAIN_ALBUM_PEAK": ALBUM_PEAK,
}


def tag_flac(path):
    from mutagen.flac import FLAC
    audio = FLAC(path)
    for key, value in VALUES.items():
        audio[key] = value
    audio.save()


def tag_mp3(path):
    from mutagen.id3 import ID3, TXXX
    tags = ID3(path)
    for key, value in VALUES.items():
        tags.add(TXXX(encoding=3, desc=key, text=[value]))
    tags.save(path, v2_version=4)


def tag_mp3_lowercase(path):
    from mutagen.id3 import ID3, TXXX
    tags = ID3(path)
    for key, value in VALUES.items():
        tags.add(TXXX(encoding=1, desc=key.lower(), text=[value]))
    tags.save(path, v2_version=3)


def tag_mp4(path):
    from mutagen.mp4 import MP4, MP4FreeForm
    audio = MP4(path)
    for key, value in VALUES.items():
        audio["----:com.apple.iTunes:" + key.lower()] = [MP4FreeForm(value.encode())]
    audio.save()


def tag_ogg(path):
    from mutagen.oggvorbis import OggVorbis
    audio = OggVorbis(path)
    for key, value in VALUES.items():
        audio[key.lower()] = value
    audio.save()


def tag_ape(path):
    from mutagen.apev2 import APEv2
    tags = APEv2(path)
    for key, value in VALUES.items():
        tags[key] = value
    tags.save(path)


FIXTURES = {
    "replaygain.flac": ("tagged.flac", tag_flac),
    "replaygain.mp3": ("id3v24.mp3", tag_mp3),
    "replaygain_v23.mp3": ("id3v23_vbr.mp3", tag_mp3_lowercase),
    "replaygain.m4a": ("aac.m4a", tag_mp4),
    "replaygain.ape": ("tagged.ape", tag_ape),
    "replaygain.ogg": ("tagged.ogg", tag_ogg),
}


def main():
    parser = argparse.ArgumentParser(description="Add ReplayGain tags to copies of the tag fixtures")
    parser.add_argument("--tags", type=Path, required=True, help="tests/fixtures/tags")
    parser.add_argument("--output", type=Path, required=True)
    arguments = parser.parse_args()
    arguments.output.mkdir(parents=True, exist_ok=True)
    for name, (source, tag) in FIXTURES.items():
        path = arguments.output / name
        shutil.copyfile(arguments.tags / source, path)
        tag(path)


if __name__ == "__main__":
    main()
