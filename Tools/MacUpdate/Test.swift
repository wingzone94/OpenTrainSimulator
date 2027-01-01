import Foundation
import CryptoKit

@main
struct TestUpdate {
    static func main() async throws {
        let args = CommandLine.arguments
        if args.count==4 {
            let file = URL(fileURLWithPath:args[1])
            let sha = args[2]
            let release = Release(tag_name:Updater.current,draft:false,assets:[
                .init(name:file.lastPathComponent,size:try file.resourceValues(forKeys:[.fileSizeKey]).fileSize!,digest:"sha256:"+sha,state:"uploaded"),
                .init(name:Release.signature,size:64,digest:nil,state:"uploaded")])
            try release.validate(Data(contentsOf:file.deletingLastPathComponent().appendingPathComponent(Release.signature)),key:Updater.key)
            print(try unpack(file,release:release,downloads:URL(fileURLWithPath:args[3])).path)
            return
        }
        // Exercise the exact stripped PATH that Finder launches use.
        let scratch = FileManager.default.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        try FileManager.default.createDirectory(at:scratch, withIntermediateDirectories:false)
        defer { try? FileManager.default.removeItem(at:scratch) }
        let marker = scratch.appendingPathComponent("probe")
        try Data("verified".utf8).write(to:marker)
        let sample = scratch.appendingPathComponent("sample.tar.xz")
        try runTool("/usr/bin/tar", ["-cJf",sample.path,"-C",scratch.path,"probe"])
        try FileManager.default.removeItem(at:marker)
        try runTool("/usr/bin/tar", ["-xf",sample.path,"-C",scratch.path])
        let recovered = try Data(contentsOf:marker)
        precondition(recovered == Data("verified".utf8))
        print("PASS system tar xz extraction with restricted PATH")
        let current = Updater.current
        precondition(current == "v0.9.0-rc.5")
        let candidate = Data("[{\"tag_name\":\"v0.9.0-rc.5\",\"draft\":false,\"assets\":[]}]".utf8)
        let fromRC4 = try Release.latest(candidate,current:"v0.9.0-rc.4")
        let repeatRC5 = try Release.latest(candidate,current:current)
        precondition(fromRC4?.tag_name == current && repeatRC5 == nil)
        let fake = Data("""
        [{"tag_name":"v0.9.0-rc.10","draft":false,"assets":[]},
         {"tag_name":"v1.0.0","draft":true,"assets":[]},
         {"tag_name":"v0.9.0-rc.9","draft":false,"assets":[]}]
        """.utf8)
        let rc = try Release.latest(fake,current:current)
        precondition(rc?.tag_name == "v0.9.0-rc.10")
        let old = try Release.latest(fake,current:"v0.9.0")
        precondition(old==nil && Release.version("v0.9.0-rc.9/..")==nil)
        do { _ = try rc!.asset(); fatalError("missing package accepted") } catch {}
        let tmp = FileManager.default.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        defer { try? FileManager.default.removeItem(at:tmp) }
        let bytes = Data("test".utf8)
        let hash = SHA256.hash(data:bytes).map{String(format:"%02x",$0)}.joined()
        let name = "OpenTrainSimulator-\(current)-Mac-x86_64.tar.xz"
        let r = Release(tag_name:current,draft:false,assets:[
            .init(name:name,size:4,digest:"sha256:"+hash,state:"uploaded"),
            .init(name:Release.signature,size:64,digest:nil,state:"uploaded")])
        let k = Curve25519.Signing.PrivateKey()
        let pub = k.publicKey.rawRepresentation
        let payload = "\(Release.repo)\n\(current)\n\(name)\n4\nsha256:\(hash)\n"
        let signature = try k.signature(for:Data(payload.utf8))
        try r.validate(signature,key:pub)
        do { try r.validate(Data(repeating:0,count:64),key:pub); fatalError("bad signature") } catch {}
        try bytes.write(to:tmp)
        try r.verifyFile(tmp)
        try Data("tEst".utf8).write(to:tmp)
        do { try r.verifyFile(tmp); fatalError("bad digest") } catch {}
        let pair = FileManager.default.temporaryDirectory.resolvingSymlinksInPath().appendingPathComponent(UUID().uuidString)
        let a = pair.appendingPathComponent("A.app"), b = pair.appendingPathComponent("B.app")
        defer { try? FileManager.default.removeItem(at:pair) }
        for d in [a,b] {
            try FileManager.default.createDirectory(at:d,withIntermediateDirectories:true)
            try bytes.write(to:d.appendingPathComponent(d.lastPathComponent))
        }
        try exchange(a,b)
        precondition(FileManager.default.fileExists(atPath:a.appendingPathComponent("B.app").path))
        precondition(FileManager.default.fileExists(atPath:b.appendingPathComponent("A.app").path))
        do { try exchange(a,pair.appendingPathComponent("missing")); fatalError("missing") } catch {}
        precondition(FileManager.default.fileExists(atPath:a.appendingPathComponent("B.app").path))
        print("PASS atomic install and rollback copy")
        print("PASS RC order, draft, stable, invalid tag, missing asset, signature, tamper and digest")
        let transport = Transport()
        try transport.check(HTTPURLResponse(url:Release.index,statusCode:200,httpVersion:nil,headerFields:nil)!)
        for status in [403,429,503] {
            do {
                try transport.check(HTTPURLResponse(url:Release.index,statusCode:status,httpVersion:nil,headerFields:nil)!)
                fatalError("accepted failed release query")
            } catch is UpdateFailure {}
        }
        print("PASS release endpoint response checks")
        let data: Data
        if args.count == 3 && args[1] == "--index" {
            // CI fetches public metadata with the runner's scoped API quota.
            // No token is bundled into the updater or passed to this process.
            data = try Data(contentsOf:URL(fileURLWithPath:args[2]))
            precondition(!data.isEmpty && data.count <= 8<<20)
        } else {
            precondition(args.count == 1)
            data = try await transport.data(Release.index,maxBytes:8<<20)
        }
        print("GitHub", try Release.latest(data,current:"v0.0.0")?.tag_name ?? "-", "update", try Release.latest(data,current:current)?.tag_name ?? "none")
    }
}
