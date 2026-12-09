package org.muffin.imgui.muffin;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.provider.Settings;
import android.util.Log;

/**
 * Entry point of the mod menu. Self-contained: it does not use MainActivity or any R resource,
 * so the smali of this package can be injected into another app.
 *
 * Injection (onCreate of the target app's main activity, after invoke-super):
 *   invoke-static {p0}, Lorg/muffin/imgui/muffin/Muffin;->start(Landroid/content/Context;)V
 */
public class Muffin extends Activity {

    private static final String TAG = "MUFFIN";

    static {
        // libshadowhook.so is pulled in by the dynamic linker as a DT_NEEDED of libimgui.so.
        // Do NOT System.loadLibrary("shadowhook"): ShadowHook 2.x has its own JNI_OnLoad that needs the
        // Java class com.bytedance.shadowhook.ShadowHook, which doesn't exist in the target game -> abort.
        System.loadLibrary("imgui");
    }

    public Muffin(Context context) {
        start(context);
    }

    /** Injection entry point. */
    public static void start(final Context context) {
        if (context == null) return;

        // Caminho principal: menu numa janela da propria activity (sem o limite de 80% de opacidade que o
        // Android impoe aos overlays, e sem precisar da permissao de sobreposicao). Ver MenuWindow.java.
        if (context instanceof Activity) {
            final Activity activity = (Activity) context;
            TouchBridge.attach(activity);   // toque sem hook: precisa estar na activity (thread principal)
            final Handler h = new Handler(context.getMainLooper());
            h.postDelayed(new Runnable() {
                int tries = 0;

                @Override
                public void run() {
                    final int r = MenuWindow.attach(activity);
                    if (r == MenuWindow.OK) return;
                    if (r == MenuWindow.RETRY && ++tries < 20) {   // ate ~20 s esperando a janela do jogo
                        h.postDelayed(this, 1000);
                        return;
                    }
                    Log.w(TAG, "Janela da activity indisponivel: usando o overlay (limitado a 80% pelo Android)");
                    startOverlay(activity);
                }
            }, 5000);
            return;
        }
        startOverlay(context);
    }

    /** Caminho antigo: overlay do sistema (MuffinService). Precisa da permissao de sobreposicao. */
    private static void startOverlay(final Context context) {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M && !Settings.canDrawOverlays(context)) {
            requestOverlayPermission(context);
            return;
        }
        final Context app = context.getApplicationContext() != null ? context.getApplicationContext() : context;
        new Handler(context.getMainLooper()).postDelayed(() -> {
            try {
                app.startService(new Intent(app, MuffinService.class));
            } catch (Throwable t) {
                Log.e(TAG, "Could not start MuffinService (is it declared in the manifest?)", t);
            }
        }, context instanceof Activity ? 0 : 5000);
    }

    /** Kept for compatibility with the original template. */
    public static void startMuffin(final Context context) {
        start(context);
    }

    private static void openOverlaySettings(Context context) {
        Intent intent = new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION,
                Uri.parse("package:" + context.getPackageName()));
        if (!(context instanceof Activity)) {
            intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        }
        try {
            context.startActivity(intent);
        } catch (Throwable t) {
            Log.e(TAG, "Could not open overlay permission settings", t);
        }
    }

    private static void requestOverlayPermission(final Context context) {
        if (context instanceof Activity) {
            try {
                new AlertDialog.Builder(context)
                        .setTitle("Permission required")
                        .setMessage("'Display over other apps' permission is required to show the mod menu. Allow it and restart the app.")
                        .setCancelable(false)
                        .setPositiveButton("Open settings", (dialog, which) -> {
                            dialog.dismiss();
                            openOverlaySettings(context);
                            System.exit(1);
                        })
                        .create().show();
                return;
            } catch (Throwable t) {
                Log.e(TAG, "Could not show permission dialog", t);
            }
        }
        openOverlaySettings(context);
    }
}
