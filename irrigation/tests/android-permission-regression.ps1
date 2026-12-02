# JVM simulation of the actual Activity permission methods; no Android/device claims.
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '../tools/Set-DevEnvironment.ps1')
$source = Get-Content (Join-Path $PSScriptRoot '../android/app/src/main/java/fi/versovahti/app/MainActivity.java') -Raw
$methods = foreach ($name in @('connect', 'hasLocalNetworkPermission', 'refreshPage', 'onRequestPermissionsResult', 'onSaveInstanceState', 'onResume')) {
    $match = [regex]::Match($source, "(?m)^    (?:@Override )?(?:private|public|protected) [^\r\n]*\b$name\([^\r\n]*\) \{")
    if (!$match.Success) { throw "Method not found: $name" }
    $start = $source.IndexOf('{', $match.Index)
    $depth = 1
    $end = $start + 1
    # These methods contain no braces inside strings/comments.
    while ($depth -gt 0 -and $end -lt $source.Length) {
        if ($source[$end] -eq '{') { $depth++ }
        if ($source[$end] -eq '}') { $depth-- }
        $end++
    }
    if ($depth -ne 0) { throw "Unclosed method: $name" }
    $source.Substring($match.Index, $end - $match.Index)
}
$fixture = @'
import java.util.*;
class Base {
    public void onRequestPermissionsResult(int code, String[] permissions, int[] grants) {}
    protected void onSaveInstanceState(Bundle state) {}
    protected void onResume() {}
}
class Build { static class VERSION { static int SDK_INT; } }
class Manifest { static class permission { static String ACCESS_LOCAL_NETWORK = "android.permission.ACCESS_LOCAL_NETWORK"; } }
class PackageManager { static int PERMISSION_GRANTED = 0; }
class R { static class string {
    static int status_local_network_permission = 1, status_connecting = 2, status_local_network_denied = 3;
} }
class Bundle { Map<String, Boolean> values = new HashMap<>(); void putBoolean(String key, boolean value) { values.put(key, value); } }
class Web {
    String url; int loads, reloads, stops;
    void loadUrl(String value) { url = value; loads++; }
    void stopLoading() { stops++; }
    void reload() { reloads++; }
    String getUrl() { return url; }
}
class Status { Object value; void setText(Object text) { value = text; } }
class Login { boolean canceled; void cancel() { canceled = true; } }
class Preferences {
    String value;
    Preferences edit() { return this; }
    Preferences putString(String key, String text) { if (!key.equals("host")) throw new AssertionError(key); value = text; return this; }
    void apply() {}
}
public class PermissionFixture extends Base {
    static final int MODE_PRIVATE = 0, LOCAL_NETWORK_REQUEST = 1;
    boolean localPermissionRequestInFlight, granted, finishing, destroyed;
    int requests, checks;
    String host;
    Web web = new Web(); Status status = new Status(); Login login;
    Preferences preferences = new Preferences();
    Preferences getPreferences(int mode) { return preferences; }
    String getString(int id, String address) { return "connecting:" + address; }
    int checkSelfPermission(String permission) { checks++; return granted ? 0 : -1; }
    void requestPermissions(String[] permissions, int code) { requests++; }
    boolean isFinishing() { return finishing; }
    boolean isDestroyed() { return destroyed; }
/* METHODS */
    static void check(boolean value, String name) { if (!value) throw new AssertionError(name); }
    public static void main(String[] args) {
        for (int api = 33; api <= 36; api++) {
            Build.VERSION.SDK_INT = api;
            PermissionFixture f = new PermissionFixture(); f.connect("192.168.42.1");
            check(f.web.loads == 1 && f.requests == 0 && f.checks == 0, "legacy Android " + api);
        }
        Build.VERSION.SDK_INT = 37;
        PermissionFixture f = new PermissionFixture(); f.connect("192.168.42.1");
        check(f.web.loads == 0 && f.requests == 1, "no traffic before permission");
        f.connect("192.168.1.70");
        check(f.requests == 1 && f.web.loads == 0, "no duplicate prompt");
        Bundle state = new Bundle(); f.onSaveInstanceState(state);
        check(state.values.get("localPermissionRequestInFlight"), "request survives state save");
        f.onRequestPermissionsResult(99, new String[0], new int[0]);
        check(f.localPermissionRequestInFlight && f.web.loads == 0, "unrelated callback");
        f.onRequestPermissionsResult(1, new String[0], new int[0]);
        check(!f.localPermissionRequestInFlight && f.web.loads == 0, "denied/canceled request");
        check(f.status.value.equals(R.string.status_local_network_denied), "denial message");
        f.granted = true; f.refreshPage();
        check(f.web.url.equals("http://192.168.1.70/") && f.preferences.value.equals(f.host), "grant in settings and retry");
        f.refreshPage(); check(f.web.reloads == 1, "existing page refresh");
        PermissionFixture g = new PermissionFixture(); g.connect("192.168.42.1");
        g.granted = true; g.onRequestPermissionsResult(1, new String[0], new int[] {0});
        check(g.web.loads == 1, "permission grant resumes connection");
        g.login = new Login(); g.granted = false; g.onResume();
        check(g.login.canceled && g.status.value.equals(R.string.status_local_network_denied), "revocation stops login");
        g.refreshPage(); check(g.web.loads == 1 && g.web.reloads == 0, "revoked permission blocks refresh");
        g.granted = true; g.destroyed = true; g.onRequestPermissionsResult(1, new String[0], new int[] {0});
        check(g.web.loads == 1, "destroyed activity cannot resume connection");
        System.out.println("PASS: Android 13-16, grant, denial/cancel, retry, revocation, callbacks and saved request state (JVM simulation)");
    }
}
'@
$outputDir = Join-Path $env:VERSOVAHTI_BUILD_ROOT 'android-permission-regression'
New-Item -ItemType Directory -Path $outputDir -Force | Out-Null
$fixturePath = Join-Path $outputDir 'PermissionFixture.java'
$fixture.Replace('/* METHODS */', ($methods -join "`n")) | Set-Content -LiteralPath $fixturePath -Encoding utf8
& (Join-Path $env:JAVA_HOME 'bin/javac.exe') -encoding UTF-8 -d $outputDir $fixturePath
if ($LASTEXITCODE -ne 0) { throw 'Permission fixture compilation failed' }
& (Join-Path $env:JAVA_HOME 'bin/java.exe') -cp $outputDir PermissionFixture
if ($LASTEXITCODE -ne 0) { throw 'Permission regression failed' }
