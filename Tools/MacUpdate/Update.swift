import Foundation
import CryptoKit

struct UpdateFailure: LocalizedError {
    var errorDescription: String?
    init(_ message: String) { errorDescription = message }
}

struct Release: Decodable {
    struct Asset: Decodable {
        let name: String
        let size: Int
        let digest: String?
        let state: String
    }
    let tag_name: String
    let draft: Bool
    let assets: [Asset]
    static let repo = "wingzone94/OpenTrainSimulator"
    static let index = URL(string:"https://api.github.com/repos/\(repo)/releases?per_page=100")!
    static let signature = "Mac-x86_64.sig"

    // Only canonical release and release-candidate tags. Compare RC10 numerically.
    static func version(_ tag: String) -> [Int]? {
        let parts = tag.components(separatedBy:"-rc.")
        guard tag.first == "v", parts.count <= 2 else { return nil }
        let numbers = parts[0].dropFirst().split(separator:".", omittingEmptySubsequences:false)
        guard numbers.count == 3 else { return nil }
        var result = [Int]()
        for n in numbers + (parts.count == 2 ? [Substring(parts[1])] : []) {
            guard let value = Int(n), value >= 0, value < 1_000_000, String(value) == n else { return nil }
            result.append(value)
        }
        if parts.count == 1 { result.append(Int.max) }
        return result
    }

    static func latest(_ data: Data, current: String) throws -> Release? {
        guard let here = version(current) else { throw UpdateFailure("現在のバージョンを確認できません。") }
        let releases = try JSONDecoder().decode([Release].self, from:data)
        let ranked = releases.compactMap { r -> ([Int], Release)? in
            guard !r.draft, let v = version(r.tag_name) else { return nil }
            return (v,r)
        }
        guard let (v, r) = ranked.max(by:{ $0.0.lexicographicallyPrecedes($1.0) }) else {
            throw UpdateFailure("公開版の情報が見つかりませんでした。")
        }
        return here.lexicographicallyPrecedes(v) ? r : nil
    }

    func asset() throws -> Asset {
        let file = "OpenTrainSimulator-\(tag_name)-Mac-x86_64.tar.zst"
        guard Self.version(tag_name) != nil,
              let a = assets.first(where:{$0.name == file && $0.state == "uploaded"}),
              a.size > 0, a.size <= 2_147_483_648,
              let digest = a.digest, digest.range(of:"^sha256:[0-9a-f]{64}$",options:.regularExpression) != nil,
              assets.contains(where:{$0.name == Self.signature && $0.size == 64 && $0.state == "uploaded"})
        else { throw UpdateFailure("\(tag_name) の署名付きIntel Mac版はまだ提供されていません。") }
        return a
    }

    func download(_ name: String) -> URL {
        URL(string:"https://github.com/\(Self.repo)/releases/download/\(tag_name)/\(name)")!
    }

    func validate(_ signature: Data, key: Data) throws {
        let a = try asset()
        let payload = "\(Self.repo)\n\(tag_name)\n\(a.name)\n\(a.size)\n\(a.digest!)\n"
        let signer = try Curve25519.Signing.PublicKey(rawRepresentation:key)
        guard signer.isValidSignature(signature, for:Data(payload.utf8)) else {
            throw UpdateFailure("更新用の署名を検証できませんでした。")
        }
    }

    func verifyFile(_ url: URL) throws {
        let a = try asset()
        let handle = try FileHandle(forReadingFrom:url)
        defer { try? handle.close() }
        var digest = SHA256()
        var count = 0
        while let chunk = try handle.read(upToCount:1<<20), !chunk.isEmpty {
            digest.update(data:chunk)
            count += chunk.count
        }
        let hex = digest.finalize().map{String(format:"%02x",$0)}.joined()
        guard count == a.size, a.digest == "sha256:"+hex else {
            throw UpdateFailure("ファイルのサイズまたはSHA-256が一致しません。")
        }
    }
}

struct Transport {
    let session: URLSession
    init() {
        let config = URLSessionConfiguration.ephemeral
        config.timeoutIntervalForRequest = 45
        config.timeoutIntervalForResource = 7200
        config.httpAdditionalHeaders = ["User-Agent":"OpenTrainSimulator-Mac-Update"]
        session = URLSession(configuration:config)
    }
    func check(_ response: URLResponse) throws {
        guard let http = response as? HTTPURLResponse, http.statusCode == 200,
              let host = http.url?.host, http.url?.scheme == "https",
              ["api.github.com","github.com","release-assets.githubusercontent.com","objects.githubusercontent.com"].contains(host)
        else { throw UpdateFailure("GitHubから取得できませんでした。通信状況や利用制限をご確認ください。") }
    }
    func data(_ url: URL, maxBytes: Int) async throws -> Data {
        let (data,response) = try await session.data(from:url)
        try check(response)
        guard data.count <= maxBytes else { throw UpdateFailure("応答サイズが上限を超えました。") }
        return data
    }
}

func runTool(_ tool: String, _ arguments: [String]) throws {
    let p = Process()
    p.executableURL = URL(fileURLWithPath:tool)
    p.arguments = arguments
    p.environment = ["PATH":"/usr/bin:/bin","COPYFILE_DISABLE":"1"]
    try p.run()
    p.waitUntilExit()
    if p.terminationStatus != 0 { throw UpdateFailure("展開またはアプリの署名検査に失敗しました。") }
}

// Only a verified, signed release can reach tar. Never replace or launch another app.
func unpack(_ source: URL, release: Release, downloads: URL) throws -> URL {
    let fs = FileManager.default
    try release.verifyFile(source)
    let staging = downloads.appendingPathComponent(".ot-"+UUID().uuidString)
    try fs.createDirectory(at:staging, withIntermediateDirectories:false, attributes:[.posixPermissions:0o700])
    defer { try? fs.removeItem(at:staging) }
    try runTool("/usr/bin/tar",["-xf",source.path,"-C",staging.path])
    let folder = staging.appendingPathComponent("OpenTrain Simulator Mac")
    let app = folder.appendingPathComponent("OpenTrain Simulator.app")
    let plist = app.appendingPathComponent("Contents/Info.plist")
    let props = try PropertyListSerialization.propertyList(from:Data(contentsOf:plist),format:nil)
    guard let info = props as? [String:Any], info["OTReleaseTag"] as? String == release.tag_name,
          app.resolvingSymlinksInPath().path == app.standardizedFileURL.path,
          fs.fileExists(atPath:app.appendingPathComponent("Contents/Helpers/OTUpdate").path),
          fs.fileExists(atPath:app.appendingPathComponent("Contents/UE4/OpenTrainSimulator/Content/Paks/OpenTrainSimulator-MacNoEditor.pak").path)
    else { throw UpdateFailure("更新版の構成が正しくありません。") }
    try runTool("/usr/bin/codesign",["--verify","--deep","--strict",app.path])
    let destination = downloads.appendingPathComponent("OpenTrain Simulator "+release.tag_name+" "+UUID().uuidString.prefix(6))
    try fs.moveItem(at:folder,to:destination)
    return destination.appendingPathComponent(app.lastPathComponent)
}

// Atomic on a single volume. If either directory cannot be exchanged, leave both untouched.
func exchange(_ installed: URL, _ staged: URL) throws {
    guard installed.path != staged.path,
          installed.resolvingSymlinksInPath().path == installed.standardizedFileURL.path,
          staged.resolvingSymlinksInPath().path == staged.standardizedFileURL.path,
          renamex_np(installed.path, staged.path, UInt32(RENAME_SWAP)) == 0
    else { throw UpdateFailure("入れ替えできませんでした。権限と保存先を確認してください。") }
}
