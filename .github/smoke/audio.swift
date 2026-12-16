// Watches the default audio output for a few seconds and says whether anything
// played on it. Used by the smoke test to hear him.
import CoreAudio
import Foundation

var dev = AudioDeviceID(0), size = UInt32(MemoryLayout<AudioDeviceID>.size)
var addr = AudioObjectPropertyAddress(mSelector: kAudioHardwarePropertyDefaultOutputDevice,
                                      mScope: kAudioObjectPropertyScopeGlobal, mElement: kAudioObjectPropertyElementMain)
if AudioObjectGetPropertyData(AudioObjectID(kAudioObjectSystemObject), &addr, 0, nil, &size, &dev) != 0 || dev == 0 {
    print("no-device"); exit(0)
}
addr.mSelector = kAudioDevicePropertyDeviceIsRunningSomewhere
let secs = Double(CommandLine.arguments.dropFirst().first ?? "4") ?? 4
let end = Date().addingTimeInterval(secs)
while Date() < end {
    var running = UInt32(0); size = 4
    if AudioObjectGetPropertyData(dev, &addr, 0, nil, &size, &running) == 0 && running != 0 { print("heard"); exit(0) }
    usleep(20000)
}
print("silent")
