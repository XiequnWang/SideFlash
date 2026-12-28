#!/usr/bin/env python3
"""Sign a finished release DMG and its appcast. Never export the signing key."""
import argparse
import datetime
import email.utils
import pathlib
import plistlib
import subprocess
import tempfile
from xml.etree import ElementTree as ET

ROOT = pathlib.Path(__file__).resolve().parents[1]
REPO = "https://github.com/XiequnWang/SideFlash"
ACCOUNT = "local.sidecar.refreshswitch"
NS = "{http://www.andymatuschak.org/xml-namespaces/sparkle}"
ET.register_namespace("sparkle", NS[1:-1])


def sign_feed(tools, info, archive, url, notes, output):
    def tool(name, *args):
        return subprocess.check_output([tools/name, "--account", ACCOUNT, *args], text=True).strip()

    if tool("generate_keys", "-p") != info["SUPublicEDKey"]:
        raise ValueError("Sparkle key does not match the public key in the build")
    signature = tool("sign_update", "-p", archive)
    tool("sign_update", "--verify", archive, signature)
    rss = make_feed(info, archive, url, notes, signature)
    with tempfile.TemporaryDirectory(dir=output.parent) as stage:
        feed = pathlib.Path(stage)/"appcast.xml"
        ET.ElementTree(rss).write(feed, encoding="utf-8", xml_declaration=True)
        tool("sign_update", feed)
        tool("sign_update", "--verify", feed)
        feed.replace(output)
    print("Verified", archive.name, "and", output)


def make_feed(info, archive, url, notes, signature):
    version = info["CFBundleShortVersionString"]
    rss = ET.Element("rss", version="2.0")
    channel = ET.SubElement(rss, "channel")
    ET.SubElement(channel, "title").text = "SideFlash"
    ET.SubElement(channel, NS+"bundleIdentifier").text = info["CFBundleIdentifier"]
    item = ET.SubElement(channel, "item")
    ET.SubElement(item, "title").text = "SideFlash "+version
    ET.SubElement(item, "link").text = REPO+"/releases/tag/v"+version
    ET.SubElement(item, "pubDate").text = email.utils.format_datetime(
        datetime.datetime.now(datetime.timezone.utc), usegmt=True)
    ET.SubElement(item, "description").text = notes
    ET.SubElement(item, NS+"version").text = info["CFBundleVersion"]
    ET.SubElement(item, NS+"shortVersionString").text = version
    ET.SubElement(item, NS+"minimumSystemVersion").text = info["LSMinimumSystemVersion"]
    ET.SubElement(item, NS+"hardwareRequirements").text = "arm64"
    ET.SubElement(item, "enclosure", {"url": url, "type": "application/octet-stream",
                                     "length": str(archive.stat().st_size), NS+"edSignature": signature})
    return rss


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=pathlib.Path, help="Release directory containing the DMG and its checksum")
    parser.add_argument("notes", type=pathlib.Path, help="Trusted bilingual release notes in HTML")
    args = parser.parse_args()
    with (ROOT/"Source/Info.plist").open("rb") as f:
        info = plistlib.load(f)
    version = info["CFBundleShortVersionString"]
    dmg = args.directory/("SideFlash-"+version+"-arm64.dmg")
    subprocess.run(["shasum", "-a", "256", "-c", dmg.name+".sha256"], cwd=args.directory, check=True)
    with tempfile.TemporaryDirectory() as stage:
        subprocess.run(["sh", ROOT/"Source/sparkle.sh", stage], check=True)
        sign_feed(pathlib.Path(stage)/"bin", info, dmg,
                  REPO+"/releases/download/v"+version+"/"+dmg.name,
                  args.notes.read_text(encoding="utf-8"), args.directory/"appcast.xml")
