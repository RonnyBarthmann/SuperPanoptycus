package de.ronnybarthmann.superpanoptycus;

import android.os.Bundle;
import org.libsdl.app.SDLActivity;

/** Savegame-Editor: dieselbe native Bibliothek, gestartet mit --editor --touch (eigener Prozess, siehe Manifest). */
public class EditorActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "SDL2_image", "main" };
    }

    @Override
    protected String[] getArguments() {
        return new String[] { "--editor", "--touch" };
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        GameActivity.finishOther(this, GameActivity.class);
        super.onCreate(savedInstanceState);
    }
}
