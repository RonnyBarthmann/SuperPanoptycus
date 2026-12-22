package de.ronnybarthmann.superpanoptycus;

import android.app.ActivityManager;
import android.content.Context;
import android.os.Bundle;
import java.util.List;
import org.libsdl.app.SDLActivity;

/** Das Spiel. SDLActivity startet die native Bibliothek "main" (siehe jni/src/Android.mk). */
public class GameActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL2", "SDL2_image", "main" };
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        finishOther(this, EditorActivity.class);     // Spiel und Editor teilen sich den Spielstand: nie gleichzeitig
        super.onCreate(savedInstanceState);
    }

    /** Beendet den Task der anderen Activity (falls vorhanden). */
    static void finishOther(Context c, Class<?> other) {
        try {
            ActivityManager am = (ActivityManager) c.getSystemService(Context.ACTIVITY_SERVICE);
            List<ActivityManager.AppTask> tasks = am.getAppTasks();
            for (ActivityManager.AppTask t : tasks) {
                android.content.ComponentName cn = t.getTaskInfo().baseIntent.getComponent();
                if (cn != null && other.getName().equals(cn.getClassName())) t.finishAndRemoveTask();
            }
        } catch (Exception e) {
            // nicht kritisch
        }
    }
}
