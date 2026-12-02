package fi.versovahti.app;

import android.Manifest;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.Insets;
import android.net.Uri;
import android.os.Bundle;
import android.os.Build;
import android.text.InputType;
import android.view.WindowInsets;
import android.webkit.HttpAuthHandler;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceError;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.Button;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.window.OnBackInvokedDispatcher;

import java.io.ByteArrayInputStream;

public final class MainActivity extends Activity {
    private static final String AP_HOST = "192.168.42.1";
    private static final long STARTUP_IMAGE_MS = 3000;
    private static final int LOCAL_NETWORK_REQUEST = 1;
    private boolean localPermissionRequestInFlight;
    private final Runnable openInitialPage = this::openInitialPage;
    private ImageView startupImage;
    private WebView web;
    private TextView status;
    private volatile String host;
    private AlertDialog login;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        localPermissionRequestInFlight = state != null && state.getBoolean("localPermissionRequestInFlight");
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setOnApplyWindowInsetsListener((view, insets) -> {
            Insets padding = insets.getInsets(WindowInsets.Type.systemBars()
                | WindowInsets.Type.displayCutout() | WindowInsets.Type.ime());
            view.setPadding(padding.left, padding.top, padding.right, padding.bottom);
            return insets;
        });
        LinearLayout bar = new LinearLayout(this);
        root.addView(bar);
        button(bar, "Yhteys", this::chooseAddress);
        button(bar, "Päivitä", this::refreshPage);
        button(bar, "Avaa selaimessa", () -> {
            if (host != null) {
                String current = web.getUrl();
                openBrowser(current != null && "/settings.html".equals(Uri.parse(current).getPath())
                    ? "/settings.html#varmuuskopio" : current);
            }
        });
        status = new TextView(this);
        root.addView(status);
        web = new WebView(this);
        root.addView(web, new LinearLayout.LayoutParams(-1, 0, 1));
        FrameLayout screen = new FrameLayout(this);
        screen.addView(root, new FrameLayout.LayoutParams(-1, -1));
        if (state == null) {
            startupImage = new ImageView(this);
            startupImage.setImageResource(R.drawable.versovahti_startup);
            startupImage.setScaleType(ImageView.ScaleType.FIT_CENTER);
            startupImage.setBackgroundColor(0xffe9ede3);
            startupImage.setContentDescription("Versovahti");
            root.setVisibility(android.view.View.INVISIBLE);
            screen.addView(startupImage, new FrameLayout.LayoutParams(-1, -1));
        }
        setContentView(screen);
        getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
            OnBackInvokedDispatcher.PRIORITY_DEFAULT, this::navigateBack);
        web.getSettings().setJavaScriptEnabled(true);
        web.getSettings().setAllowFileAccess(false);
        web.getSettings().setAllowContentAccess(false);
        web.setWebChromeClient(new WebChromeClient());
        web.setWebViewClient(new DeviceClient());
        web.setDownloadListener((url, agent, disposition, type, size) -> openBrowser(filePage()));
        if (startupImage == null) {
            openInitialPage();
        } else {
            startupImage.postDelayed(openInitialPage, STARTUP_IMAGE_MS);
        }
    }

    private void openInitialPage() {
        if (startupImage != null) {
            FrameLayout screen = (FrameLayout) startupImage.getParent();
            screen.getChildAt(0).setVisibility(android.view.View.VISIBLE);
            screen.removeView(startupImage);
            startupImage = null;
        }
        String saved = getPreferences(MODE_PRIVATE).getString("host", "");
        if (isLocalIpv4(saved)) connect(saved);
        else chooseAddress();
    }

    private void button(LinearLayout bar, String label, Runnable action) {
        Button button = new Button(this);
        button.setText(label);
        button.setAllCaps(false);
        button.setOnClickListener(view -> action.run());
        bar.addView(button, new LinearLayout.LayoutParams(0, -2, 1));
    }

    private void chooseAddress() {
        EditText address = new EditText(this);
        address.setSingleLine(true);
        address.setHint("192.168.1.70");
        if (host != null) address.setText(host);
        AlertDialog dialog = new AlertDialog.Builder(this)
            .setTitle("Yhdistä Versovahtiin")
            .setMessage("Liity ensin puhelimen Wi-Fi-asetuksista kotiverkkoon tai Versovahdin tukiasemaan.")
            .setView(address)
            .setPositiveButton("Yhdistä", null)
            .setNeutralButton("Oletustukiasema", (d, which) -> connect(AP_HOST))
            .setNegativeButton("Peruuta", null)
            .create();
        dialog.show();
        dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(view -> {
            String value = address.getText().toString().trim();
            if (!isLocalIpv4(value)) {
                address.setError("Anna paikallinen IPv4-osoite, esimerkiksi 192.168.1.70.");
                return;
            }
            dialog.dismiss();
            connect(value);
        });
    }

    static boolean isLocalIpv4(String address) {
        String[] parts = address.split("\\.", -1);
        if (parts.length != 4) return false;
        for (String part : parts) {
            if (!part.matches("0|[1-9][0-9]{0,2}") || Integer.parseInt(part) > 255) return false;
        }
        int first = Integer.parseInt(parts[0]);
        int second = Integer.parseInt(parts[1]);
        return first == 10 || (first == 172 && second >= 16 && second <= 31)
            || (first == 192 && second == 168);
    }

    private void connect(String address) {
        web.stopLoading();
        if (login != null) login.cancel();
        host = address;
        getPreferences(MODE_PRIVATE).edit().putString("host", address).apply();
        if (!hasLocalNetworkPermission()) {
            status.setText(R.string.status_local_network_permission);
            if (!localPermissionRequestInFlight) {
                localPermissionRequestInFlight = true;
                requestPermissions(new String[] { Manifest.permission.ACCESS_LOCAL_NETWORK }, LOCAL_NETWORK_REQUEST);
            }
            return;
        }
        status.setText(getString(R.string.status_connecting, address));
        web.loadUrl("http://" + address + "/");
    }

    private boolean hasLocalNetworkPermission() {
        return Build.VERSION.SDK_INT < 37
            || checkSelfPermission(Manifest.permission.ACCESS_LOCAL_NETWORK) == PackageManager.PERMISSION_GRANTED;
    }

    private void refreshPage() {
        if (host == null) return;
        if (!hasLocalNetworkPermission() || web.getUrl() == null) connect(host);
        else web.reload();
    }

    @Override public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] grantResults) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults);
        if (requestCode != LOCAL_NETWORK_REQUEST) return;
        localPermissionRequestInFlight = false;
        if (isFinishing() || isDestroyed()) return;
        if (hasLocalNetworkPermission() && host != null) connect(host);
        else status.setText(R.string.status_local_network_denied);
    }

    @Override protected void onSaveInstanceState(Bundle state) {
        state.putBoolean("localPermissionRequestInFlight", localPermissionRequestInFlight);
        super.onSaveInstanceState(state);
    }

    @Override protected void onResume() {
        super.onResume();
        if (web != null && host != null && !hasLocalNetworkPermission()) {
            web.stopLoading();
            if (login != null) login.cancel();
            status.setText(localPermissionRequestInFlight
                ? R.string.status_local_network_permission : R.string.status_local_network_denied);
        }
    }

    private boolean isDevice(Uri uri) {
        return host != null && "http".equals(uri.getScheme()) && host.equals(uri.getEncodedAuthority());
    }

    private String filePage() {
        String url = web.getUrl();
        return url != null && "/history.html".equals(Uri.parse(url).getPath())
            ? "/history.html" : "/settings.html#varmuuskopio";
    }

    private void openBrowser(String page) {
        Uri uri = Uri.parse(page == null ? "" : page);
        if (!isDevice(uri)) uri = Uri.parse("http://" + host + (page != null && page.startsWith("/") ? page : "/"));
        try {
            startActivity(new Intent(Intent.ACTION_VIEW, uri));
        } catch (ActivityNotFoundException exception) {
            status.setText(R.string.status_browser_missing);
        }
    }

    private final class DeviceClient extends WebViewClient {
        @Override public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
            return !hasLocalNetworkPermission() || !isDevice(request.getUrl());
        }

        @Override public WebResourceResponse shouldInterceptRequest(WebView view, WebResourceRequest request) {
            if (hasLocalNetworkPermission() && isDevice(request.getUrl())) return null;
            return new WebResourceResponse("text/plain", "UTF-8", new ByteArrayInputStream(new byte[0]));
        }

        @Override public void onReceivedError(WebView view, WebResourceRequest request, WebResourceError error) {
            if (request.isForMainFrame()) status.setText(hasLocalNetworkPermission()
                ? R.string.status_connection_failed : R.string.status_local_network_denied);
        }

        @Override public void onPageFinished(WebView view, String url) {
            if (!hasLocalNetworkPermission() || !isDevice(Uri.parse(url))) return;
            view.evaluateJavascript("(() => {"
                + "const controls=['config-backup','config-restore-file','history-export'];"
                + "for(const id of controls){const el=document.getElementById(id);if(!el)continue;"
                + "el.disabled=true;el.title='Käytä sovelluksen Avaa selaimessa -painiketta';"
                + "const label=document.querySelector('label[for='+id+']');"
                + "if(label)label.textContent='Palauta tiedosto selaimessa';"
                + "else el.textContent=id==='history-export'?'Vie CSV selaimessa':'Lataa varmuuskopio selaimessa';}"
                + "return !!document.querySelector('header .brand');})()", loaded -> {
                    if ("true".equals(loaded)) status.setText(host);
                });
        }

        @Override public void onReceivedHttpAuthRequest(WebView view, HttpAuthHandler handler, String server, String realm) {
            if (!hasLocalNetworkPermission() || host == null || !host.equals(server) || login != null || isFinishing()) {
                handler.cancel();
                return;
            }
            LinearLayout fields = new LinearLayout(MainActivity.this);
            fields.setOrientation(LinearLayout.VERTICAL);
            EditText user = new EditText(MainActivity.this);
            user.setHint("Käyttäjätunnus");
            user.setSingleLine(true);
            EditText password = new EditText(MainActivity.this);
            password.setHint("Salasana");
            password.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PASSWORD);
            fields.addView(user);
            fields.addView(password);
            login = new AlertDialog.Builder(MainActivity.this)
                .setTitle("Kirjaudu Versovahtiin")
                .setView(fields)
                .setPositiveButton("Kirjaudu", (d, which) -> handler.proceed(user.getText().toString(), password.getText().toString()))
                .setNegativeButton("Peruuta", (d, which) -> handler.cancel())
                .setOnCancelListener(d -> handler.cancel())
                .create();
            login.setOnDismissListener(d -> login = null);
            login.show();
        }
    }

    private void navigateBack() {
        if (web.canGoBack()) web.goBack();
        else finish();
    }

    @Override protected void onDestroy() {
        if (startupImage != null) startupImage.removeCallbacks(openInitialPage);
        if (login != null) login.cancel();
        ((LinearLayout) web.getParent()).removeView(web);
        web.destroy();
        super.onDestroy();
    }
}
