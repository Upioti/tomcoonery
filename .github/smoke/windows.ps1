# End-to-end smoke test of Tomcoonery.exe on a real Windows desktop: launches
# it, drives it with synthetic mouse and key input, and checks its windows,
# its settings file and the registry. Run it on two builds to compare them.
param([Parameter(Mandatory)] [string] $Exe, [Parameter(Mandatory)] [string] $Label)
$ErrorActionPreference = 'Continue'
Add-Type @"
using System; using System.Text; using System.Threading; using System.Collections.Generic; using System.Runtime.InteropServices;
public static class U {
    public delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc f, IntPtr l);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] static extern void mouse_event(uint f, int dx, int dy, uint d, IntPtr e);
    [DllImport("user32.dll")] static extern void keybd_event(byte vk, byte scan, uint f, IntPtr e);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern IntPtr FindWindow(string c, string t);
    public static IntPtr FindClass(string c) { return FindWindow(c, null); }   // PowerShell would turn a null title into ""
    public static IntPtr FindTitle(string t) { return FindWindow(null, t); }
    [DllImport("dwmapi.dll")] static extern int DwmGetWindowAttribute(IntPtr h, int a, out RECT r, int n);
    [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h, int x, int y, int w, int hh, bool repaint);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
    public static int FrameTop(IntPtr h) { RECT r; if (DwmGetWindowAttribute(h, 9, out r, 16) != 0) GetWindowRect(h, out r); return r.T; }
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
    struct RECT { public int L, T, R, B; }
    public class Win { public string Cls; public int X, Y, W, H; public override string ToString() { return Cls + "@" + X + "," + Y + " " + W + "x" + H; } }
    public static List<Win> Visible(uint pid) {
        var list = new List<Win>();
        EnumWindows((h, l) => {
            uint p; GetWindowThreadProcessId(h, out p);
            if (p != pid || !IsWindowVisible(h)) return true;
            var s = new StringBuilder(64); GetClassName(h, s, 64); RECT r; GetWindowRect(h, out r);
            list.Add(new Win { Cls = s.ToString(), X = r.L, Y = r.T, W = r.R - r.L, H = r.B - r.T });
            return true;
        }, IntPtr.Zero);
        return list;
    }
    public static void Move(int x, int y) { SetCursorPos(x, y); mouse_event(1, 0, 0, 0, IntPtr.Zero); }
    public static void Click(int x, int y) { Move(x, y); Thread.Sleep(150); mouse_event(2, 0, 0, 0, IntPtr.Zero); Thread.Sleep(80); mouse_event(4, 0, 0, 0, IntPtr.Zero); }
    public static void Right(int x, int y) { Move(x, y); Thread.Sleep(150); mouse_event(8, 0, 0, 0, IntPtr.Zero); Thread.Sleep(80); mouse_event(16, 0, 0, 0, IntPtr.Zero); }
    public static void Down() { mouse_event(2, 0, 0, 0, IntPtr.Zero); }
    public static void Up() { mouse_event(4, 0, 0, 0, IntPtr.Zero); }
    public static void Key(byte vk) { keybd_event(vk, 0, 0, IntPtr.Zero); Thread.Sleep(30); keybd_event(vk, 0, 2, IntPtr.Zero); Thread.Sleep(50); }
}
"@
[void][U]::SetProcessDPIAware()

$Ini = "$env:APPDATA\Tomcoonery\raccoon.ini"
$Run = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$Results = @()
function Check($Name, [scriptblock] $Test) {
    $ok = $false; try { $ok = [bool](& $Test) } catch {}
    $script:Results += [pscustomobject]@{ Name = $Name; Ok = $ok }
    Write-Host ("{0} {1}" -f ($(if ($ok) { 'PASS' } else { 'FAIL' })), $Name)
    if (-not $ok) { Write-Host "::warning::$Label`: '$Name' failed; his windows then: $((Wins) -join '; ')" }
}
function Within($Secs, [scriptblock] $Test) { $end = (Get-Date).AddSeconds($Secs); do { if (& $Test) { return $true }; Start-Sleep -Milliseconds 250 } while ((Get-Date) -lt $end); return $false }
function Wins { [U]::Visible([uint32]$script:P.Id) }
function Has($Like) { @(Wins | Where-Object { $_.Cls -like $Like }).Count -gt 0 }
function Him { Wins | Where-Object { $_.Cls -like 'TomcooneryLayer*' } | Sort-Object { $_.W * $_.H } -Descending | Select-Object -First 1 }
function OnHim($Frac = 0.75) { $w = Him; if ($w) { @([int]($w.X + $w.W / 2), [int]($w.Y + $w.H * $Frac)) } }
# Right-clicks him until his menu shows, trying a few points down his middle (some are see-through).
function OpenMenu { foreach ($f in 0.75, 0.6, 0.5, 0.85) { $at = OnHim $f; if ($at) { [U]::Right($at[0], $at[1]); if (Within 2 { Has 'TomcooneryMenu' }) { return $true } } }; return $false }
function Quit { Get-Process Tomcoonery, released -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep 1 }
function Den($X, $Y) { $d = Wins | Where-Object { $_.Cls -eq 'TomcooneryBurrow' } | Select-Object -First 1; if ($d) { $k = $d.W / 400; [U]::Click([int]($d.X + ($X + .5) * $k), [int]($d.Y + ($Y + .5) * $k)) } }
function IniValue($Key) { if (Test-Path $Ini) { (Select-String -Path $Ini -Pattern "^$Key=(.*)$" | Select-Object -First 1).Matches.Groups[1].Value } }
function Keys([byte[]] $Vks) { foreach ($v in $Vks) { [U]::Key($v) } }
function Snap($Name) {
    Add-Type -AssemblyName System.Windows.Forms, System.Drawing
    $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($bmp); $g.CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size); $bmp.Save("screen-$Label-$Name.png"); $g.Dispose(); $bmp.Dispose()
}

Quit
Write-Host "::notice::$Label`: the Run key exists before the test: $(Test-Path $Run)"
Remove-Item "$env:APPDATA\Tomcoonery" -Recurse -Force -ErrorAction SilentlyContinue
Remove-ItemProperty $Run -Name Tomcoonery -ErrorAction SilentlyContinue

# ---- first launch: he shows you around the burrow ----------------------------
$P = Start-Process $Exe -PassThru
Check 'first launch opens the burrow by itself' { Within 10 { Has 'TomcooneryBurrow' } }
Check 'first launch is still running' { -not $P.HasExited }
Check 'settings are saved, with the burrow seen' { (IniValue burrow) -eq '1' }
Write-Host "  windows: $((Wins) -join '; ')"
Snap 1-burrow
Den 55 62
Check 'clicking the straw hat puts it on him' { Within 2 { (IniValue hat) -eq '2' } }
Den 122 200
Check 'clicking a fur jar changes his fur' { Within 2 { (IniValue fur) -eq '2' } }
Den 270 234
Check "'With Windows' adds him to the Run key" { Within 2 { $null -ne (Get-ItemProperty $Run -Name Tomcoonery -ErrorAction SilentlyContinue) } }
Write-Host "  run key: $((Get-ItemProperty $Run -Name Tomcoonery -ErrorAction SilentlyContinue).Tomcoonery)"
Den 270 234
Check "turning 'With Windows' off removes it" { Within 2 { $null -eq (Get-ItemProperty $Run -Name Tomcoonery -ErrorAction SilentlyContinue) } }
Den 50 16; Start-Sleep -Milliseconds 500
Keys 8, 8, 8, 0x43, 0x41, 0x42, 0x0D                  # three backspaces, "cab", Enter
Check 'renaming him from the keyboard' { Within 2 { (IniValue name) -eq 'cab' } }
Snap 2-dressed
Keys 0x1B
Check 'Esc closes the burrow' { Within 3 { -not (Has 'TomcooneryBurrow') } }
Check 'he comes back out when the burrow closes' { Within 8 { Has 'TomcooneryLayer*' } }

# ---- out on the desktop ------------------------------------------------------
Start-Sleep 2
$at = OnHim; if ($at) { [U]::Click($at[0], $at[1]) }
Check 'still running after a boop' { -not $P.HasExited }
Check 'right-clicking him opens his menu' { OpenMenu }
Snap 3-menu
Keys 0x1B
Check 'Esc closes his menu (it has the keyboard)' { Within 3 { -not (Has 'TomcooneryMenu') } }
[void](OpenMenu)
[U]::Click(30, 400)
Check 'clicking elsewhere closes his menu' { Within 3 { -not (Has 'TomcooneryMenu') } }
[void](OpenMenu)
Keys 0x28, 0x28, 0x0D                                  # Down, Down, Enter: the strawberry
Check 'tossing a strawberry from the menu' { Within 3 { @(Wins | Where-Object { $_.Cls -like 'TomcooneryLayer*' }).Count -ge 2 } }
Snap 4-snack
Start-Sleep 9
# Pick him up and fling him up and to the right; if he does not come along, try another point on him.
$moved = $false
foreach ($f in 0.6, 0.75, 0.5) {
    $before = Him; $at = OnHim $f; if (-not $at) { break }
    [U]::Move($at[0], $at[1]); Start-Sleep -Milliseconds 150; [U]::Down(); Start-Sleep -Milliseconds 50
    $x = $at[0]; $y = $at[1]
    for ($i = 0; $i -lt 24; $i++) { $x += 14; $y -= 9; [U]::Move($x, $y); Start-Sleep -Milliseconds 16; if ($i -eq 12) { $mid = Him } }
    [U]::Up()
    Start-Sleep -Milliseconds 250; $after = Him
    Write-Host "  fling from $($at -join ','): he was at $before, mid-drag $mid, now $after"
    if ($before -and $after -and ($after.X - $before.X) -gt 100) { $moved = $true; break }
    Start-Sleep 3
}
Check 'dragging and flinging moves him' { $moved }
Snap 5-thrown
Check 'still running after being thrown' { -not $P.HasExited }
# ---- standing on a window, riding it, falling off ------------------------------
# A window from another process at (250, 300), 600 x 300. Its top edge is a ledge.
$LP = Start-Process notepad -PassThru
[void](Within 15 { $LP.Refresh(); $LP.MainWindowHandle -ne [IntPtr]::Zero }); Start-Sleep 1
[void][U]::MoveWindow($LP.MainWindowHandle, 250, 300, 600, 300, $true); Start-Sleep 1
$lw = $LP.MainWindowHandle
Write-Host "::notice::$Label`: window to stand on: $lw, top $([U]::FrameTop($lw))"
function Feet { $w = Him; if ($w) { $w.Y + $w.H } else { -1 } }
# On the edge: his feet on it, or (fishing, say) his picture straddling it with something hanging below.
function Near($Top) { $w = Him; if (-not $w) { return $false }; $b = $w.Y + $w.H; ([math]::Abs($b - $Top) -le 14) -or ($w.Y -lt $Top - 20 -and $b -gt $Top + 20 -and $b -lt $Top + 160) }
function Below($Top) { $w = Him; $w -and $w.Y -gt $Top }
$top = [U]::FrameTop($lw)
# Carry him over the window and let go; he may wriggle off or be busy, so try a few times.
$landed = $false
foreach ($f in 0.6, 0.75, 0.5) {
    $at = OnHim $f; if (-not $at) { Start-Sleep 2; continue }
    [U]::Move($at[0], $at[1]); Start-Sleep -Milliseconds 150; [U]::Down(); Start-Sleep -Milliseconds 50
    $dx = (550 - $at[0]) / 20; $dy = (180 - $at[1]) / 20
    for ($i = 1; $i -le 20; $i++) { [U]::Move([int]($at[0] + $dx * $i), [int]($at[1] + $dy * $i)); Start-Sleep -Milliseconds 30 }
    Start-Sleep -Milliseconds 400; [U]::Up()               # no speed left: he drops straight down
    if (Within 5 { Near $top }) { $landed = $true; break }
    Start-Sleep 2
}
Check 'dropped over a window, he lands on its top' { $landed }
Write-Host "::notice::$Label`: on a window: feet at $(Feet), its top at $top; $((Wins) -join '; ')"
Snap 6-on-window
for ($i = 1; $i -le 90; $i++) { [void][U]::MoveWindow($lw, 250 + [int](80 * $i / 90), 300 + [int](100 * $i / 90), 600, 300, $true); Start-Sleep -Milliseconds 16 }   # gently: a jerk throws him
$top = [U]::FrameTop($lw)
Check 'he rides the window when it moves' { Within 4 { Near $top } }
Write-Host "::notice::$Label`: riding: feet at $(Feet), its top at $top"
Snap 7-riding
[void][U]::ShowWindow($lw, 6)                              # minimise
Check 'he falls off when the window is minimised' { Within 6 { -not (Near $top) } }   # not on that edge any more
Write-Host "::notice::$Label`: after minimising: feet at $(Feet)"
Stop-Process -Id $LP.Id -Force -ErrorAction SilentlyContinue
Start-Sleep 3
$msg = [U]::FindClass('TomcooneryMsg')
Write-Host "  message window: $msg"
[void][U]::PostMessage($msg, 0x8001, [IntPtr]1, [IntPtr]0x0202)  # the tray icon, clicked
Check 'clicking the tray icon opens the burrow' { Within 3 { Has 'TomcooneryBurrow' } }
Den 11 120; Keys 0x1B                                 # a click on the earth gives it the keyboard
[void](Within 3 { -not (Has 'TomcooneryBurrow') })
$P2 = Start-Process $Exe -PassThru
Check 'a second copy exits by itself' { Within 5 { $P2.HasExited } }
Check 'a second copy opens the burrow in the first' { Within 3 { Has 'TomcooneryBurrow' } }
Den 11 120; Keys 0x1B                                 # a click on the earth gives it the keyboard
[void](Within 3 { -not (Has 'TomcooneryBurrow') }); Start-Sleep 4

# ---- goodbye -----------------------------------------------------------------
[void](Within 15 { Has 'TomcooneryLayer*' }); Start-Sleep 2           # he climbs back out of his hole first
Write-Host "::notice::$Label`: before Goodbye: $((Wins) -join '; ')"
$opened = OpenMenu
Write-Host "::notice::$Label`: menu opened for Goodbye: $opened; $((Wins) -join '; ')"
Keys 0x26, 0x0D                                        # Up from nothing lands on Goodbye
Start-Sleep 1; Write-Host "::notice::$Label`: a second after Goodbye: exited=$($P.HasExited); $((Wins) -join '; ')"
Check 'Goodbye quits the app' { Within 10 { $P.HasExited } }
Check 'his settings survive quitting' { (IniValue name) -eq 'cab' }

Quit
$Results | ForEach-Object { "{0}`t{1}" -f $(if ($_.Ok) { 'PASS' } else { 'FAIL' }), $_.Name } | Set-Content "results-$Label.txt"
$fails = @($Results | Where-Object { -not $_.Ok }).Count
Write-Host "$Label`: $($Results.Count - $fails) passed, $fails failed"
