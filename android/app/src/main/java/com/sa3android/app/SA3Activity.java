package com.sa3android.app;

import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageInfo;
import android.content.res.AssetManager;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.util.Log;
import android.view.DisplayCutout;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowManager;

import org.libsdl.app.SDLActivity;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileOutputStream;
import java.io.FileReader;
import java.io.FileWriter;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.concurrent.CountDownLatch;

public class SA3Activity extends SDLActivity {
    private static final String TAG = "SA3Android";
    private static final int REQ_PICK_ROM = 4103;

    private volatile CountDownLatch mRomPickLatch;
    private volatile String mPickedRomPath = "";

    @Override
    protected String[] getLibraries() {
        return new String[] {
            "SDL2",
            "sa3"
        };
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        extractBundledAssetsIfNeeded();
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        super.onCreate(savedInstanceState);
        applyImmersiveMode();
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            applyImmersiveMode();
        }
    }

    private void applyImmersiveMode() {
        View decor = getWindow().getDecorView();
        decor.setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
            | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
            | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
            | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_FULLSCREEN
        );
    }

    private void extractBundledAssetsIfNeeded() {
        File filesDir = getFilesDir();
        File stampFile = new File(filesDir, ".sa3_assets_stamp");
        String currentStamp = getAppStamp();

        if (stampFile.exists() && new File(filesDir, "data/lua/characters/sonic.lua").exists()) {
            try (BufferedReader br = new BufferedReader(new FileReader(stampFile))) {
                String saved = br.readLine();
                if (currentStamp.equals(saved)) {
                    return;
                }
            } catch (IOException ignored) {
            }
        }

        AssetManager am = getAssets();
        copyAssetTree(am, "data/lua", new File(filesDir, "data/lua"));
        copyAssetTree(am, "mods", new File(filesDir, "mods"));

        try (FileWriter fw = new FileWriter(stampFile)) {
            fw.write(currentStamp);
        } catch (IOException e) {
            Log.w(TAG, "Failed to write assets stamp", e);
        }
    }

    private String getAppStamp() {
        try {
            PackageInfo pi = getPackageManager().getPackageInfo(getPackageName(), 0);
            return pi.versionCode + ":" + pi.lastUpdateTime;
        } catch (Exception e) {
            return "1";
        }
    }

    private void copyAssetTree(AssetManager am, String assetPath, File dstDir) {
        String[] entries;
        try {
            entries = am.list(assetPath);
        } catch (IOException e) {
            Log.w(TAG, "Failed to list asset path: " + assetPath, e);
            return;
        }
        if (entries == null || entries.length == 0) {
            copySingleAsset(am, assetPath, dstDir);
            return;
        }
        if (!dstDir.exists() && !dstDir.mkdirs()) {
            Log.w(TAG, "Failed to create dir: " + dstDir.getAbsolutePath());
            return;
        }
        for (String name : entries) {
            copyAssetTree(am, assetPath + "/" + name, new File(dstDir, name));
        }
    }

    private void copySingleAsset(AssetManager am, String assetPath, File dstFile) {
        File parent = dstFile.getParentFile();
        if (parent != null && !parent.exists()) {
            parent.mkdirs();
        }
        try (InputStream in = am.open(assetPath);
             OutputStream out = new FileOutputStream(dstFile)) {
            byte[] buf = new byte[16384];
            int n;
            while ((n = in.read(buf)) != -1) {
                out.write(buf, 0, n);
            }
        } catch (IOException e) {
            Log.w(TAG, "Failed to copy asset " + assetPath + " -> " + dstFile, e);
        }
    }

    /**
     * Called from native C (touch_controls.c) to obtain display cutout safe-area
     * insets [left, top, right, bottom] in physical pixels so touch controls
     * never overlap notches, camera punch-holes, or curved edges.
     */
    public int[] getSafeInsets() {
        int[] out = new int[] { 0, 0, 0, 0 };
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            try {
                View decor = getWindow().getDecorView();
                WindowInsets insets = decor.getRootWindowInsets();
                if (insets != null) {
                    DisplayCutout cutout = insets.getDisplayCutout();
                    if (cutout != null) {
                        out[0] = cutout.getSafeInsetLeft();
                        out[1] = cutout.getSafeInsetTop();
                        out[2] = cutout.getSafeInsetRight();
                        out[3] = cutout.getSafeInsetBottom();
                    }
                }
            } catch (Exception ignored) {
            }
        }
        return out;
    }

    /**
     * Called from native C (Platform_PickRomFile) on the SDL thread.
     * Opens the system file picker, copies the selected .gba ROM into internal
     * storage as baserom_sa3.gba, and returns its path (or "" on cancel/error).
     */
    public String pickRomFile() {
        mPickedRomPath = "";
        final CountDownLatch latch = new CountDownLatch(1);
        mRomPickLatch = latch;

        runOnUiThread(() -> {
            try {
                Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                intent.addCategory(Intent.CATEGORY_OPENABLE);
                intent.setType("*/*");
                startActivityForResult(intent, REQ_PICK_ROM);
            } catch (Exception e) {
                Log.e(TAG, "Failed to launch ROM picker", e);
                mRomPickLatch = null;
                latch.countDown();
            }
        });

        try {
            latch.await();
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
            return "";
        }
        return mPickedRomPath;
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        if (requestCode == REQ_PICK_ROM) {
            String resultPath = "";
            if (resultCode == Activity.RESULT_OK && data != null && data.getData() != null) {
                Uri uri = data.getData();
                File dst = new File(getFilesDir(), "baserom_sa3.gba");
                try (InputStream in = getContentResolver().openInputStream(uri);
                     OutputStream out = new FileOutputStream(dst)) {
                    if (in != null) {
                        byte[] buf = new byte[65536];
                        int n;
                        while ((n = in.read(buf)) != -1) {
                            out.write(buf, 0, n);
                        }
                        resultPath = dst.getAbsolutePath();
                    }
                } catch (IOException e) {
                    Log.e(TAG, "Failed to copy picked ROM", e);
                }
            }
            mPickedRomPath = resultPath;
            CountDownLatch latch = mRomPickLatch;
            mRomPickLatch = null;
            if (latch != null) {
                latch.countDown();
            }
            return;
        }
        super.onActivityResult(requestCode, resultCode, data);
    }
}
