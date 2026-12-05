YT IMPORTER (VST3) - paste a YouTube link, get a WAV you can drag into FL Studio

BUILD (same process as Chess Synth - new, separate GitHub repo):
1. On GitHub, create a new repository called yt-importer.
2. Upload everything from this unzipped folder (CMakeLists.txt, Source, .github).
3. Open the Actions tab and wait for the green check (about 5-10 minutes).
4. Download "YTImporter-VST3" from the run's Artifacts and unzip it.
   (It's big, ~150 MB, because it carries yt-dlp and ffmpeg inside.)

INSTALL:
5. Copy the whole "YT Importer.vst3" folder into
      C:\Program Files\Common Files\VST3
6. In FL Studio: Options > Manage plugins > Find installed plugins.
   Add "YT Importer" from the plugin database (it loads as an instrument).

USE:
- Click Paste (or type) a YouTube link, then Download as WAV.
- When it's done, drag the green box into the FL Studio Playlist or Channel Rack.
- Files are saved in Documents\YT Importer.
- If downloads stop working one day, click "Update yt-dlp" (YouTube changes often).

Only download audio you have the rights to use. Downloading from YouTube
breaks YouTube's terms of service, and most music is copyrighted.
