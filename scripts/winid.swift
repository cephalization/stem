// Prints the id of the first normal on-screen window owned by the given process.
import CoreGraphics
import Foundation
let pid = Int32(CommandLine.arguments[1])!
let list = CGWindowListCopyWindowInfo([.optionOnScreenOnly], kCGNullWindowID) as! [[String: Any]]
for w in list {
    if let p = w[kCGWindowOwnerPID as String] as? Int32, p == pid,
       let n = w[kCGWindowNumber as String] as? Int,
       let layer = w[kCGWindowLayer as String] as? Int, layer == 0 {
        print(n)
        break
    }
}
