#pragma once
#include <juce_core/juce_core.h>
#include <string>
#include <atomic>

// Runs yt-dlp + ffmpeg in a background thread and reports progress.
class Downloader : private juce::Thread
{
public:
    enum class State { Idle, Working, Done, Failed };

    Downloader() : juce::Thread("YT Downloader") {}
    ~Downloader() override
    {
        cancel();
        stopThread(8000);
    }

    // ---- locations ----
    static juce::File userToolsDir()
    {
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("YTImporter").getChildFile("bin");
    }
    static juce::File bundledToolsDir()
    {
        return juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
    }
    static juce::File outputDir()
    {
        return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("YT Importer");
    }
    static juce::File findTool(const juce::String& name)
    {
        auto user = userToolsDir().getChildFile(name);
        if (user.existsAsFile()) return user;
        return bundledToolsDir().getChildFile(name);
    }

    // ---- validation ----
    static bool isValidYouTubeUrl(const juce::String& url)
    {
        if (!(url.startsWithIgnoreCase("https://") || url.startsWithIgnoreCase("http://")))
            return false;
        for (auto c : url)
            if (c <= 32 || c == '"') return false; // no spaces, control chars or quotes
        const auto host = juce::URL(url).getDomain().toLowerCase();
        return host == "youtu.be" || host == "youtube.com" || host.endsWith(".youtube.com");
    }

    // ---- control (call from the message thread) ----
    void startDownload(const juce::String& rawUrl)
    {
        if (isThreadRunning()) return;
        const auto url = rawUrl.trim();
        if (!isValidYouTubeUrl(url))
        {
            setMessage("That doesn't look like a YouTube link (needs to start with https://).");
            state = State::Failed;
            return;
        }
        job = Job::Download;
        urlToGet = url;
        progress = -1.0;
        cancelled = false;
        state = State::Working;
        setMessage("Starting...");
        startThread();
    }

    void startUpdate()
    {
        if (isThreadRunning()) return;
        job = Job::Update;
        progress = -1.0;
        cancelled = false;
        state = State::Working;
        setMessage("Updating yt-dlp...");
        startThread();
    }

    void cancel()
    {
        cancelled = true;
        const juce::ScopedLock sl(lock);
        if (activeProcess != nullptr) activeProcess->kill();
    }

    bool isBusy() const { return state.load() == State::Working; }
    State getState() const { return state.load(); }
    double getProgress() const { return progress.load(); }
    juce::String getMessage() const { const juce::ScopedLock sl(lock); return message; }
    juce::File getResultFile() const { const juce::ScopedLock sl(lock); return resultFile; }

private:
    enum class Job { Download, Update };

    void setMessage(const juce::String& m) { const juce::ScopedLock sl(lock); message = m; }
    void fail(const juce::String& m) { setMessage(m); state = State::Failed; }
    static juce::String q(const juce::String& s) { return "\"" + s + "\""; }

    // Runs a command and feeds each output line to the callback. Returns exit code, or -1 if it couldn't start.
    template <typename LineFn>
    int runCommand(const juce::String& command, LineFn onLine)
    {
        juce::ChildProcess proc;
        {
            const juce::ScopedLock sl(lock);
            activeProcess = &proc;
        }

        int exitCode = -1;
        if (proc.start(command))
        {
            std::string pending;
            char buf[2048];
            for (;;)
            {
                const int n = proc.readProcessOutput(buf, (int) sizeof(buf));
                if (n <= 0) break;
                pending.append(buf, (size_t) n);
                size_t pos;
                while ((pos = pending.find_first_of("\r\n")) != std::string::npos)
                {
                    const auto line = juce::String::fromUTF8(pending.data(), (int) pos).trim();
                    pending.erase(0, pos + 1);
                    if (line.isNotEmpty()) onLine(line);
                }
            }
            proc.waitForProcessToFinish(20000);
            exitCode = (int) proc.getExitCode();
        }

        {
            const juce::ScopedLock sl(lock);
            activeProcess = nullptr;
        }
        return exitCode;
    }

    void run() override
    {
        if (job == Job::Download) doDownload();
        else doUpdate();
    }

    void doDownload()
    {
        const auto ytdlp = findTool("yt-dlp.exe");
        const auto ffmpeg = findTool("ffmpeg.exe");
        if (!ytdlp.existsAsFile() || !ffmpeg.existsAsFile())
        {
            fail("Can't find yt-dlp.exe / ffmpeg.exe. They should sit next to the plugin file (see README).");
            return;
        }

        const auto out = outputDir();
        out.createDirectory();
        const auto jobDir = out.getChildFile("_job_" + juce::String(juce::Time::currentTimeMillis()));
        jobDir.createDirectory();

        const juce::String cmd = q(ytdlp.getFullPathName())
            + " --no-playlist --newline --no-colors --force-overwrites --restrict-filenames"
            + " -x --audio-format wav"
            + " --ffmpeg-location " + q(ffmpeg.getParentDirectory().getFullPathName())
            + " -o " + q(jobDir.getChildFile("%(title).80s.%(ext)s").getFullPathName())
            + " -- " + q(urlToGet);

        juce::String lastError;
        const int code = runCommand(cmd, [this, &lastError](const juce::String& line)
        {
            if (line.startsWith("[download]"))
            {
                const auto rest = line.fromFirstOccurrenceOf("[download]", false, false).trim();
                if (rest.isNotEmpty() && juce::CharacterFunctions::isDigit(rest[0]))
                {
                    const double pct = juce::jlimit(0.0, 100.0, rest.getDoubleValue());
                    progress = pct / 100.0;
                    setMessage("Downloading... " + juce::String((int) pct) + "%");
                }
            }
            else if (line.startsWith("[ExtractAudio]") || line.startsWith("[ffmpeg]"))
            {
                progress = 1.0;
                setMessage("Converting to WAV...");
            }
            else if (line.startsWithIgnoreCase("ERROR"))
            {
                lastError = line;
            }
        });

        if (cancelled)
        {
            jobDir.deleteRecursively();
            fail("Cancelled.");
            return;
        }

        if (code != 0)
        {
            jobDir.deleteRecursively();
            fail(lastError.isNotEmpty() ? lastError
                                        : "yt-dlp failed (code " + juce::String(code) + "). Try the Update yt-dlp button.");
            return;
        }

        juce::Array<juce::File> wavs;
        jobDir.findChildFiles(wavs, juce::File::findFiles, false, "*.wav");
        if (wavs.isEmpty())
        {
            jobDir.deleteRecursively();
            fail("Finished, but no WAV file was produced.");
            return;
        }

        const auto finalFile = out.getChildFile(wavs[0].getFileName()).getNonexistentSibling();
        if (!wavs[0].moveFileTo(finalFile))
        {
            fail("Couldn't move the WAV into " + out.getFullPathName());
            return;
        }
        jobDir.deleteRecursively();

        {
            const juce::ScopedLock sl(lock);
            resultFile = finalFile;
        }
        progress = 1.0;
        setMessage("Done: " + finalFile.getFileName());
        state = State::Done;
    }

    void doUpdate()
    {
        const auto userBin = userToolsDir();
        userBin.createDirectory();
        const auto userExe = userBin.getChildFile("yt-dlp.exe");
        if (!userExe.existsAsFile())
        {
            const auto bundled = bundledToolsDir().getChildFile("yt-dlp.exe");
            if (!bundled.existsAsFile() || !bundled.copyFileTo(userExe))
            {
                fail("Can't find yt-dlp.exe to update.");
                return;
            }
        }

        juce::String last;
        const int code = runCommand(q(userExe.getFullPathName()) + " -U",
                                    [&last](const juce::String& line) { last = line; });
        if (code == 0) { setMessage(last.isNotEmpty() ? last : juce::String("yt-dlp is up to date.")); state = State::Done; }
        else           { fail(last.isNotEmpty() ? last : juce::String("Update failed.")); }
    }

    Job job = Job::Download;
    juce::String urlToGet;
    std::atomic<State> state { State::Idle };
    std::atomic<double> progress { -1.0 };
    std::atomic<bool> cancelled { false };

    mutable juce::CriticalSection lock;
    juce::String message;
    juce::File resultFile;
    juce::ChildProcess* activeProcess = nullptr;
};
