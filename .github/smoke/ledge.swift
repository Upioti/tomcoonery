// A plain window for him to stand on, driven from the smoke test through
// standard input: "move x y w h" (top-left coordinates, y down), "mini", "quit".
import Cocoa

let app = NSApplication.shared
app.setActivationPolicy(.regular)
let top = NSScreen.screens[0].frame.height
func frame(_ a: [Double]) -> NSRect { NSRect(x: a[0], y: top - a[1] - a[3], width: a[2], height: a[3]) }
let start = CommandLine.arguments.dropFirst().compactMap { Double($0) }
let win = NSWindow(contentRect: NSRect(x: 0, y: 0, width: 100, height: 100),
                   styleMask: [.titled, .closable, .miniaturizable, .resizable], backing: .buffered, defer: false)
win.title = "ledge"
win.setFrame(frame(start), display: true)
win.makeKeyAndOrderFront(nil)
app.activate(ignoringOtherApps: true)
DispatchQueue.global().async {
    while let line = readLine() {
        let words = line.split(separator: " ").map(String.init)
        DispatchQueue.main.async {
            switch words.first {
            case "move": win.setFrame(frame(words.dropFirst().compactMap { Double($0) }), display: true)
            case "mini": win.miniaturize(nil)
            case "quit": exit(0)
            default: break
            }
        }
    }
    exit(0)
}
app.run()
