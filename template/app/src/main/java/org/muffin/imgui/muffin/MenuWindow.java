package org.muffin.imgui.muffin;

import android.app.Activity;
import android.graphics.PixelFormat;
import android.os.Build;
import android.os.IBinder;
import android.util.Log;
import android.view.Gravity;
import android.view.WindowManager;

/**
 * Coloca o menu (MuffinSurface) numa janela DA PROPRIA activity do jogo, em vez de um overlay do sistema.
 *
 * Por que: desde o Android 12 o sistema forca alpha <= 0.8 em todo overlay TYPE_APPLICATION_OVERLAY com
 * FLAG_NOT_TOUCHABLE (DisplayPolicy.adjustWindowParamsLw, "maximum obscuring opacity"). Medido no aparelho:
 * dumpsys window mostrava "ty=APPLICATION_OVERLAY ... alpha=0.8". Essa regra so vale para janelas de alerta do
 * sistema; uma TYPE_APPLICATION_PANEL presa a activity (mesmo app) nao e limitada, e o toque continua passando para
 * a activity (FLAG_NOT_TOUCHABLE), onde o TouchBridge entrega ao ImGui o que cair sobre o menu.
 *
 * De quebra: nao precisa da permissao "sobrepor a outros apps", e a janela some sozinha quando o jogo vai para o
 * fundo (e filha da activity). Se algo falhar, o Muffin volta para o overlay antigo (MuffinService).
 */
final class MenuWindow {

    private static final String TAG = "MUFFIN";
    private static MuffinSurface surface;

    private MenuWindow() {}

    static final int OK = 1, RETRY = 0, FAILED = -1;

    /** OK = menu na janela da activity; RETRY = a janela da activity ainda nao existe; FAILED = use o overlay. */
    static int attach(Activity activity) {
        try {
            if (surface != null && surface.isAttachedToWindow()) return OK;
            if (activity == null || activity.isFinishing()) return FAILED;
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.JELLY_BEAN_MR1 && activity.isDestroyed()) return FAILED;

            final IBinder token = activity.getWindow().getDecorView().getWindowToken();
            if (token == null) return RETRY;   // a janela da activity ainda nao existe

            final MuffinSurface s = new MuffinSurface(activity);
            final WindowManager.LayoutParams p = new WindowManager.LayoutParams(
                    WindowManager.LayoutParams.MATCH_PARENT,
                    WindowManager.LayoutParams.MATCH_PARENT,
                    WindowManager.LayoutParams.TYPE_APPLICATION_PANEL,
                    WindowManager.LayoutParams.FLAG_HARDWARE_ACCELERATED
                            | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN
                            | WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS
                            | WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                            | WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL
                            | WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE,
                    PixelFormat.TRANSLUCENT);
            p.token = token;
            p.gravity = Gravity.START | Gravity.TOP;
            p.x = p.y = 0;
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
                p.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            }
            activity.getWindowManager().addView(s, p);
            surface = s;
            Log.i(TAG, "Menu na janela da activity (TYPE_APPLICATION_PANEL, sem limite de 80%)");
            return OK;
        } catch (Throwable t) {
            Log.e(TAG, "MenuWindow.attach falhou", t);
            return FAILED;
        }
    }
}
