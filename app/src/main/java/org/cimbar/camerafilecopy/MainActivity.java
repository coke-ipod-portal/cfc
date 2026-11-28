package org.cimbar.camerafilecopy;

import org.opencv.android.CameraActivity;
import org.opencv.android.CameraBridgeViewBase.CvCameraViewFrame;
import org.opencv.android.OpenCVLoader;
import org.opencv.core.Mat;
import org.opencv.android.CameraBridgeViewBase;
import org.opencv.android.CameraBridgeViewBase.CvCameraViewListener2;

import android.annotation.SuppressLint;
import android.app.AlertDialog;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.os.Bundle;
import android.util.Log;
import android.view.GestureDetector;
import android.view.MotionEvent;
import android.view.SurfaceView;
import android.view.WindowManager;
import android.webkit.MimeTypeMap;
import android.widget.CompoundButton;
import android.widget.Toast;
import androidx.annotation.Nullable;
import androidx.core.view.GestureDetectorCompat;

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

public class MainActivity extends CameraActivity implements CvCameraViewListener2 {
    private static final String TAG = "cfc::MainActivity";
    private static final int CREATE_FILE = 11;

    private GestureDetectorCompat mDetector;
    private Toast introToast;

    private CameraBridgeViewBase mOpenCvCameraView;
    private ModeSelToggle mModeSwitch;
    private volatile int modeVal = 0;
    private volatile int detectedMode = 68;
    private String dataPath;
    // All save queue state is confined to the UI thread.
    private final ArrayList<String> pendingSaves = new ArrayList<>();
    private String activePath;
    private boolean chooserOpen;
    private boolean resumed;
    private boolean retryDialogOpen;
    private boolean nativeLoaded;

    public MainActivity() {
        Log.i(TAG, "Instantiated new " + this.getClass());
    }

    /** Called when the activity is first created. */
    @Override
    public void onCreate(Bundle savedInstanceState) {
        Log.i(TAG, "called onCreate");
        super.onCreate(savedInstanceState);

        //! [ocv_loader_init]
        if (OpenCVLoader.initLocal()) {
            Log.i(TAG, "OpenCV loaded successfully");
            System.loadLibrary("cfc-cpp");
            nativeLoaded = true;
        } else {
            Log.e(TAG, "OpenCV initialization failed!");
            (Toast.makeText(this, "OpenCV initialization failed!", Toast.LENGTH_LONG)).show();
            finish();
            return;
        }
        //! [ocv_loader_init]

        //! [keep_screen]
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN);
        //! [keep_screen]

        this.dataPath = this.getFilesDir().getPath();
        if (savedInstanceState != null) {
            activePath = savedInstanceState.getString("activePath");
            chooserOpen = savedInstanceState.getBoolean("chooserOpen");
            ArrayList<String> saved = savedInstanceState.getStringArrayList("pendingSaves");
            if (saved != null) pendingSaves.addAll(saved);
        }
        //this.dataPath = this.getExternalFilesDir(null).getPath(); // for manual testing

        setContentView(R.layout.activity_main);

        mOpenCvCameraView = (CameraBridgeViewBase) findViewById(R.id.main_surface);
        mOpenCvCameraView.setVisibility(SurfaceView.VISIBLE);
        mOpenCvCameraView.setCvCameraViewListener(this);

        // set up mode toggle
        mModeSwitch = (ModeSelToggle) findViewById(R.id.mode_switch);
        mModeSwitch.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            public void onCheckedChanged(CompoundButton buttonView, boolean isChecked) {
                if (isChecked) {
                    modeVal = detectedMode;
                } else {
                    modeVal = 0;
                }
            }
        });

        // Set up the swipe gestures
        mDetector = new GestureDetectorCompat(this, new FlingGestureListener());

        // and the hint toast
        introToast = Toast.makeText(this, "↕ Swipe to encode data! Or use cimbar.org :)",  Toast.LENGTH_LONG);
    }

    @Override
    public void onStart() {
        super.onStart();
        if (introToast == null || mModeSwitch == null) return;
        introToast.show();
        // reset autodetect
        mModeSwitch.setChecked(false);
        modeVal = 0;
    }

    @Override
    public void onPause() {
        resumed = false;
        // Stop camera callbacks before tearing down the native decoder.
        if (mOpenCvCameraView != null) mOpenCvCameraView.disableView();
        if (nativeLoaded) shutdownJNI();
        super.onPause();
    }

    @Override
    public void onResume() {
        super.onResume();
        resumed = true;
        if (mOpenCvCameraView != null) mOpenCvCameraView.enableView();
        if (activePath != null && !chooserOpen) showRetryDialog();
        else startNextSave();
    }

    @Override
    protected void onSaveInstanceState(Bundle outState) {
        super.onSaveInstanceState(outState);
        outState.putString("activePath", activePath);
        outState.putBoolean("chooserOpen", chooserOpen);
        outState.putStringArrayList("pendingSaves", new ArrayList<>(pendingSaves));
    }

    @Override
    protected List<? extends CameraBridgeViewBase> getCameraViewList() {
        return Collections.singletonList(mOpenCvCameraView);
    }

    @Override
    public void onDestroy() {
        if (mOpenCvCameraView != null) mOpenCvCameraView.disableView();
        if (nativeLoaded) shutdownJNI();
        super.onDestroy();
    }

    @Override
    public void onCameraViewStarted(int width, int height) {
    }

    @Override
    public void onCameraViewStopped() {
    }

    @Override
    public Mat onCameraFrame(CvCameraViewFrame frame) {
        // get current camera frame as OpenCV Mat object
        Mat mat = frame.rgba();

        // native call to process current camera frame
        String res = processImageJNI(mat.getNativeObjAddr(), this.dataPath, this.modeVal);

        // res will contain a file path if we completed a transfer. Ask the user where to save it
        if (res.startsWith("/")) {
            if (res.length() == 2 && res.charAt(1) == '4') {
                detectedMode = 4;
            }
            else if (res.length() == 3 && res.charAt(1) == '6' && res.charAt(2) == '6') {
                detectedMode = 66;
            }
            else if (res.length() == 3 && res.charAt(1) == '6' && res.charAt(2) == '7') {
                detectedMode = 67;
            }
            else {
                detectedMode = 68;
            }
            runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    mModeSwitch.setChecked(true);
                    mModeSwitch.setModeVal(detectedMode);
                }
            });

        }
        else if (!res.isEmpty()) {
            final String filename = res;
            runOnUiThread(() -> {
                pendingSaves.add(filename);
                startNextSave();
            });
        }

        // return processed frame for live preview
        return mat;
    }

    // mimetype helper
    protected static String getMimeType(String filename) {
        String mt = null;
        int extIdx = filename.lastIndexOf('.');
        if (extIdx >= 0) {
            String ext = filename.substring(extIdx + 1).toLowerCase();
            if (!ext.isEmpty()) {
                mt = MimeTypeMap.getSingleton().getMimeTypeFromExtension(ext);
            }
        }
        if (mt == null) {
            mt = "*/*";
        }
        return mt;
    }

    private void startNextSave() {
        if (!resumed || activePath != null || pendingSaves.isEmpty()) return;
        activePath = new File(dataPath, pendingSaves.remove(0)).getPath();
        launchSaveChooser();
    }

    private void launchSaveChooser() {
        Intent intent = new Intent(Intent.ACTION_CREATE_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        String filename = new File(activePath).getName();
        intent.setType(getMimeType(filename));
        intent.putExtra(Intent.EXTRA_TITLE, filename);
        chooserOpen = true;
        try {
            startActivityForResult(intent, CREATE_FILE);
        } catch (ActivityNotFoundException e) {
            chooserOpen = false;
            Log.e(TAG, "No document picker available", e);
            showRetryDialog();
        }
    }

    private void showRetryDialog() {
        if (!resumed || activePath == null || chooserOpen || retryDialogOpen) return;
        retryDialogOpen = true;
        new AlertDialog.Builder(this)
            .setTitle("File not saved")
            .setMessage("The received file is still stored in the app. Try saving it again, or discard it?")
            .setCancelable(false)
            .setPositiveButton("Retry", (dialog, which) -> {
                retryDialogOpen = false;
                launchSaveChooser();
            })
            .setNegativeButton("Discard", (dialog, which) -> {
                retryDialogOpen = false;
                if (!new File(activePath).delete())
                    Log.w(TAG, "Could not remove received temporary file");
                activePath = null;
                startNextSave();
            })
            .show();
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, @Nullable Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != CREATE_FILE || activePath == null) return;
        chooserOpen = false;
        boolean saved = false;
        if (resultCode == RESULT_OK && data != null && data.getData() != null) {
            try (InputStream istream = new FileInputStream(activePath);
                 OutputStream ostream = getContentResolver().openOutputStream(data.getData())) {
                if (ostream == null) throw new IOException("Could not open destination");
                byte[] buf = new byte[8192];
                int length;
                while ((length = istream.read(buf)) != -1) ostream.write(buf, 0, length);
                ostream.flush();
                // Mark success only after both streams close without error.
            } catch (Exception e) {
                Log.e(TAG, "Failed to save received file", e);
                showRetryDialog();
                return;
            }
            saved = true;
        }
        if (saved) {
            if (!new File(activePath).delete())
                Log.w(TAG, "Could not remove received temporary file");
            activePath = null;
            startNextSave();
        } else {
            showRetryDialog();
        }
    }

    private native String processImageJNI(long mat, String path, int modeInt);
    private native void shutdownJNI();

    @Override
    public boolean onTouchEvent(MotionEvent event){
        if (this.mDetector.onTouchEvent(event)) {
            return true;
        }
        return super.onTouchEvent(event);
    }
    @SuppressLint("ClickableViewAccessibility")
    class FlingGestureListener extends GestureDetector.SimpleOnGestureListener {
        private static final String TAG = "Gestures";

        // We only want fling gestures to trigger the view transitions, not scrolling.
        @Override
        public boolean onFling(MotionEvent event1, MotionEvent event2,
                               float velocityX, float velocityY) {
            final int THRESHOLD = 100;
            final int VEL_THRESHOLD = 100;

            if (Math.abs(velocityY) < VEL_THRESHOLD)
                return false;
            if (Math.abs(event1.getY() - event2.getY()) < THRESHOLD)
                return false;
            if (mOpenCvCameraView != null)
                mOpenCvCameraView.disableView();
            if (introToast != null)
                introToast.cancel();

            Intent intent = new Intent(MainActivity.this, WebViewActivity.class);
            intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            startActivity(intent);
            return true;
        }
    }

}
