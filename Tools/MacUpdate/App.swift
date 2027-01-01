import AppKit

#if !TESTING
@main
#endif
@MainActor
final class Updater: NSObject, NSApplicationDelegate {
    static let key = Data(base64Encoded:"zlIo04f9Lkv1iNeklipSebJt3PLzsxDkt/XZf5DW8+I=")!
    static let current = "v0.9.0-rc.5"
    let transport = Transport()
    let panel = NSPanel(contentRect:NSRect(x:0,y:0,width:440,height:148),styleMask:[.titled],backing:.buffered,defer:false)
    let status = NSTextField(labelWithString:"GitHubで更新を確認しています…")
    let bar = NSProgressIndicator()
    var download: URLSessionDownloadTask?
    var timer: Timer?

    static func main() {
        let app = NSApplication.shared
        let delegate = Updater()
        app.setActivationPolicy(.accessory)
        app.delegate = delegate
        withExtendedLifetime(delegate) { app.run() }
    }

    func applicationDidFinishLaunching(_ notification: Notification) {
        NSApp.activate(ignoringOtherApps:true)
        panel.title = "OpenTrain Simulator の更新"
        status.frame = NSRect(x:24,y:96,width:395,height:24)
        status.font = .systemFont(ofSize:15, weight:.medium)
        panel.contentView?.addSubview(status)
        bar.frame = NSRect(x:24,y:66,width:390,height:16)
        bar.startAnimation(nil)
        panel.contentView?.addSubview(bar)
        let cancel = NSButton(title:"キャンセル",target:self,action:#selector(cancelUpdate))
        cancel.frame = NSRect(x:295,y:14,width:122,height:34)
        panel.contentView?.addSubview(cancel)
        panel.center()
        panel.makeKeyAndOrderFront(nil)
        Task {
            do { try await check() }
            catch { message("更新を中止しました",error.localizedDescription+"\n現在のアプリは変更されていません。") }
            NSApp.terminate(nil)
        }
    }

    @objc func cancelUpdate() {
        download?.cancel()
        NSApp.terminate(nil)
    }

    @discardableResult func message(_ title:String, _ text:String, action:String?=nil) -> Bool {
        panel.orderOut(nil)
        let alert = NSAlert()
        alert.messageText = title
        alert.informativeText = text
        alert.addButton(withTitle:action ?? "閉じる")
        if action != nil { alert.addButton(withTitle:"キャンセル") }
        return alert.runModal() == .alertFirstButtonReturn
    }

    func fetch(_ url: URL, into file: URL) async throws {
        try await withCheckedThrowingContinuation { (continuation: CheckedContinuation<Void,Error>) in
            let net = transport
            let task = net.session.downloadTask(with:url) { temp,response,error in
                do {
                    if let error = error { throw error }
                    guard let temp = temp, let response = response else { throw UpdateFailure("ダウンロードに失敗しました。") }
                    try net.check(response)
                    try FileManager.default.moveItem(at:temp,to:file)
                    continuation.resume()
                } catch { continuation.resume(throwing:error) }
            }
            download = task
            task.resume()
        }
    }

    func check() async throws {
        let data = try await transport.data(Release.index,maxBytes:8<<20)
        guard let next = try Release.latest(data,current:Self.current) else {
            message("利用できる更新はありません","現在のバージョンは \(Self.current) です。")
            return
        }
        let file = try next.asset()
        let sig = try await transport.data(next.download(Release.signature),maxBytes:64)
        try next.validate(sig,key:Self.key)
        let size = ByteCountFormatter.string(fromByteCount:Int64(file.size),countStyle:.file)
        guard message("新しいバージョンがあります","\(Self.current) → \(next.tag_name)   •   Intel Mac   •   \(size)\n\nGitHubから取得し、ダウンロードフォルダに別のアプリとして保存します。現在のアプリとセーブは残ります。",action:"ダウンロード") else { return }
        let fs = FileManager.default
        let dest = try fs.url(for:.downloadsDirectory,in:.userDomainMask,appropriateFor:nil,create:true).resolvingSymlinksInPath()
        if let bytes = try dest.resourceValues(forKeys:[.volumeAvailableCapacityKey]).volumeAvailableCapacity,
           bytes < file.size + 16_000_000_000 { throw UpdateFailure("ダウンロードと展開に必要な空き容量が不足しています。") }
        let temp = fs.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        defer { try? fs.removeItem(at:temp) }
        status.stringValue = "\(next.tag_name) をダウンロード中"
        bar.isIndeterminate = false
        bar.maxValue = Double(file.size)
        panel.makeKeyAndOrderFront(nil)
        timer = Timer.scheduledTimer(withTimeInterval:0.4,repeats:true) { [weak self] _ in
            Task { @MainActor in
                if let task = self?.download { self?.bar.doubleValue = Double(task.countOfBytesReceived) }
            }
        }
        defer { timer?.invalidate() }
        try await fetch(next.download(file.name),into:temp)
        timer?.invalidate()
        download = nil
        status.stringValue = "署名とファイルを検証し、更新版を展開しています…"
        panel.contentView?.subviews.compactMap{$0 as? NSButton}.forEach{$0.isEnabled=false}
        bar.isIndeterminate = true
        bar.startAnimation(nil)
        let app = try await Task.detached { try unpack(temp,release:next,downloads:dest) }.value
        let installed = URL(fileURLWithPath:"/Applications/OpenTrain Simulator.app",isDirectory:true)
        let helper = installed.appendingPathComponent("Contents/Helpers/OTUpdate")
        if URL(fileURLWithPath:CommandLine.arguments[0]).standardizedFileURL.path == helper.path,
           message("更新版を検証しました","ゲームを終了してから「入れ替える」を押すと、アプリケーション内を更新します。旧版はダウンロードフォルダに残ります。キャンセルすると更新版だけを保存します。",action:"入れ替える") {
            let active = NSWorkspace.shared.runningApplications.contains {
                $0.bundleURL?.resolvingSymlinksInPath().path == installed.path
            }
            do {
                guard !active else { throw UpdateFailure("ゲームがまだ起動中です。") }
                guard let info = NSDictionary(contentsOf:installed.appendingPathComponent("Contents/Info.plist")),
                      info["OTReleaseTag"] as? String == Self.current else {
                    throw UpdateFailure("インストール済みのバージョンが変わっています。")
                }
                try runTool("/usr/bin/codesign",["--verify","--deep","--strict",app.path])
                try exchange(installed,app)
            } catch {
                message("手動で更新してください",error.localizedDescription+"\\n更新版の保存先\\n"+app.path)
                NSWorkspace.shared.activateFileViewerSelecting([app])
                return
            }
            let backup = app.deletingLastPathComponent().appendingPathComponent("OpenTrain Simulator "+Self.current+" (backup).app")
            try? fs.moveItem(at:app,to:backup)
            let saved = fs.fileExists(atPath:app.path) ? app : backup
            message("更新が完了しました","アプリケーションから "+next.tag_name+" を開けます。\\n旧版の保存先\\n"+saved.path)
            NSWorkspace.shared.activateFileViewerSelecting([installed])
            return
        }
        if message("更新版を保存しました","現在のゲームを終了してから、新しいアプリを開いてください。\n\n"+app.path,action:"Finderで表示") {
            NSWorkspace.shared.activateFileViewerSelecting([app])
        }
    }
}
