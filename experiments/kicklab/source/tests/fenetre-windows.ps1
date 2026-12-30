# Opens the packaged program as the user does, clicks on its front and keeps pictures of it.
param([string]$programme, [string]$images)
Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies System.Drawing.Common, System.Drawing.Primitives, System.Console, System.Runtime -TypeDefinition @'
using System; using System.Runtime.InteropServices; using System.Drawing;
public static class F {
  [StructLayout(LayoutKind.Sequential)] public struct R { public int L, T, Ri, B; }
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out R r);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
  [DllImport("user32.dll")] public static extern IntPtr SendMessageTimeoutW(IntPtr h, uint m, IntPtr w, IntPtr l, uint f, uint t, out IntPtr r);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int w, int hh, uint f);
  static void Send(IntPtr h, uint m, int w, int x, int y) {
    IntPtr r; if (SendMessageTimeoutW(h, m, (IntPtr)w, (IntPtr)((y << 16) | (x & 0xffff)), 2, 20000, out r) == IntPtr.Zero) throw new Exception("la fenetre ne repond plus");
  }
  // x and y as on the 1600 x 900 drawing
  public static void Click(IntPtr h, int x, int y) {
    R r; GetClientRect(h, out r);
    double s = Math.Min(r.Ri / 1600.0, r.B / 900.0);
    int px = (int)((r.Ri - 1600 * s) / 2 + x * s), py = (int)((r.B - 900 * s) / 2 + y * s);
    Send(h, 0x200, 0, px, py); Send(h, 0x201, 1, px, py); Send(h, 0x202, 0, px, py);
  }
  public static string Photo(IntPtr h, string file) {
    R r; GetClientRect(h, out r);
    using (var b = new Bitmap(r.Ri, r.B)) {
      using (var g = Graphics.FromImage(b)) { var dc = g.GetHdc(); PrintWindow(h, dc, 3); g.ReleaseHdc(dc); }
      b.Save(file);
      return r.Ri + " x " + r.B;
    }
  }
}
'@
New-Item -ItemType Directory -Force $images | Out-Null
$p = Start-Process $programme -PassThru
for ($i = 0; $i -lt 60 -and $p.MainWindowHandle -eq 0; $i++) { Start-Sleep -Milliseconds 500; $p.Refresh() }
Start-Sleep 3
$h = $p.MainWindowHandle
if ($h -eq 0) { throw 'pas de fenetre' }
$null = [F]::SetWindowPos($h, [IntPtr]::Zero, 0, 0, 1616, 939, 4)
Start-Sleep 1
[F]::Photo($h, "$images/1-depart.png")
[F]::Click($h, 694, 564); Start-Sleep 1; [F]::Photo($h, "$images/2-machines.png") # C
[F]::Click($h, 1335, 28); Start-Sleep 3; [F]::Photo($h, "$images/3-chargee.png")  # CHARGER
[F]::Click($h, 1450, 498); [F]::Click($h, 1073, 844); [F]::Click($h, 1365, 752); Start-Sleep 1 # STEP, pads 1 and 7
[F]::Click($h, 482, 762); Start-Sleep 2; [F]::Photo($h, "$images/4-pas.png") # PLAY
[F]::Click($h, 139, 151); Start-Sleep 1; [F]::Photo($h, "$images/5-mixeur.png")
$p.Refresh()
if ($p.HasExited) { throw "arrete avec le code $($p.ExitCode)" }
$p.Kill()
