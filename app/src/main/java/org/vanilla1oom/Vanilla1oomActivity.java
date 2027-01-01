package org.vanilla1oom;

import android.os.Bundle;
import android.system.Os;
import java.io.File;
import java.util.ArrayList;
import java.util.List;
import org.libsdl.app.SDLActivity;

public class Vanilla1oomActivity extends SDLActivity {
    private String dataDirPath;
    private String filesDirPath;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        initPaths();
        super.onCreate(savedInstanceState);
    }

    private void initPaths() {
        if (filesDirPath != null) {
            return;
        }
        try {
            File filesDir = getFilesDir();
            filesDirPath = filesDir.getAbsolutePath();
            dataDirPath = filesDirPath;
            Os.setenv("HOME", filesDirPath, true);
            Os.setenv("XDG_CONFIG_HOME", filesDirPath, true);
            Os.setenv("XDG_DATA_HOME", filesDirPath, true);
        } catch (Exception ignored) {
        }
    }

    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "SDL2_mixer", "main" };
    }

    @Override
    protected String[] getArguments() {
        initPaths();
        List<String> args = new ArrayList<>();
        args.add("-log");
        args.add(new File(dataDirPath, "1oom.log").getAbsolutePath());
        args.add("-user");
        args.add(filesDirPath);
        args.add("-data");
        args.add(dataDirPath);
        File soundfont = new File(dataDirPath, "soundfont.sf2");
        if (soundfont.isFile()) {
            args.add("-soundfont");
            args.add(soundfont.getAbsolutePath());
        }
        if (getIntent() != null) {
            String extraArgs = getIntent().getStringExtra("args");
            if (extraArgs != null) {
                String trimmed = extraArgs.trim();
                if (!trimmed.isEmpty()) {
                    for (String arg : trimmed.split("\\s+")) {
                        args.add(arg);
                    }
                }
            }
        }
        return args.toArray(new String[0]);
    }
}
