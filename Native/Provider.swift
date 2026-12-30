import Foundation
import ExtensionFoundation
import CoreGraphics

// A small, local-only encoding of a wallpaper picker entry. Swift's synthesized
// enum and nested record encodings match the wallpaper service's Codable model.
// No input archive, external file, or decoder class is supplied by a client.
private struct Catalog: Encodable {
    struct Key: Encodable { let id: String }
    enum Availability: Encodable { case none }
    enum Refresh: Encodable { case `default` }
    enum Badge: Encodable { case dynamic }
    enum Preview: Encodable { case image(url: URL) }
    struct Descriptor: Encodable {
        let provider, identifier: String
        let files: [URL] = []
        let configuration: Data
    }
    struct ChoiceKey: Encodable { let id: String; let descriptor: Descriptor }
    struct Choice: Encodable {
        let id: ChoiceKey
        let provider, identifier, name, localizedDescription: String
        let thumbnail: Preview
        let isDownloaded = true
        let options: [String] = []
    }
    struct Item: Encodable {
        let id: ChoiceKey
        let localizedName: String
        let thumbnail: Preview
        let choice: Choice
        let contentBadge = Badge.dynamic
        let showInTopLevel = true
        let sortOrder: Int
        let disposability = Availability.none
    }
    struct Section: Encodable {
        let id = Key(id: "bloom.grid")
        let localizedName = "ASCII Bloom"
        let items: [Item]
        let disposability = Availability.none
        let sortOrder = -50
        let sortID = Key(id: "com.apple.wallpaper.aerials")
        let shouldHideItemLabels = false
    }
    struct Panel: Encodable {
        let groups: [Section]
        let refreshPolicy = Refresh.default
        let isModificationDisabled = false
    }
    let desktop, screenSaver: Panel

    static func encode() throws -> AnyObject? {
        guard let provider = Bundle.main.bundleIdentifier,
              let type = NSClassFromString("WallpaperSettingsViewModelsXPC") as? NSSecureCoding.Type
        else { return nil }
        var items = [Item]()
        for definition in BloomScenes() {
            guard let scene = definition["id"], let title = definition["title"],
                  let poster = definition["poster"],
                  let url = Bundle.main.url(forResource: poster, withExtension: "png")
            else { continue }
            let descriptor = Descriptor(provider: provider, identifier: scene, configuration: Data(scene.utf8))
            let id = ChoiceKey(id: scene, descriptor: descriptor)
            let image = Preview.image(url: url)
            let isChinese = Locale.preferredLanguages.first?.hasPrefix("zh") == true
            let sceneName: String, description: String
            switch scene {
            case "kanagawa":
                sceneName = "The Great Wave"
                description = isChinese ? "葛饰北斋 · 固定字符网格" : "Hokusai · Fixed ASCII grid"
            case "sunrise":
                sceneName = "Impression, Sunrise"
                description = isChinese ? "莫奈 · 固定字符网格" : "Monet · Fixed ASCII grid"
            case "inkwell":
                sceneName = "Mid-Autumn"
                description = isChinese ? "墨池 · 行草" : "Calligraphy in a pool of ASCII"
            case "dragons":
                sceneName = "Nine Dragons"
                description = isChinese ? "陈容 · 九景可在应用内切换" : "Chen Rong · Nine views available in the app"
            case "crane":
                sceneName = "Paper Crane"
                description = isChinese ? "ASCII Bloom · 纸上的光" : "ASCII Bloom · Light across folded paper"
            case "starry":
                sceneName = "The Starry Night"
                description = isChinese ? "梵高 · 固定字符网格" : "Van Gogh · Fixed ASCII grid"
            case "amber":
                sceneName = "Amber"
                description = isChinese ? "暖光下的鱼群与水草" : "Fish and aquatic plants in warm light"
            case "creek":
                sceneName = "Shallow Stream"
                description = isChinese ? "浅流中的卵石与游鱼" : "Pebbles and fish in shallow water"
            case "garden":
                sceneName = "Green Valley"
                description = isChinese ? "游鱼穿行水草之间" : "Fish weaving through aquatic plants"
            case "arowana":
                sceneName = "Arowana"
                description = isChinese ? "独自在裸缸中游弋" : "A solitary swimmer in a bare tank"
            case "haoliang":
                sceneName = "Haoliang / Blackline Tail Tetras"
                description = isChinese ? "黑尾大勾成群游弋" : "The original aquarium study"
            case "studio":
                sceneName = "My Aquarium"
                description = isChinese ? "在 ASCII Bloom 应用中布置鱼缸" : "Arrange your tank in the ASCII Bloom app"
            case "rain":
                sceneName = "Listening to Rain"
                description = isChinese ? "伞沿滴水，猫走过雨巷" : "A cat takes shelter beneath a dripping umbrella"
            case "train":
                sceneName = "Night Train"
                description = isChinese ? "远山、灯火与车窗倒影" : "Distant hills, lit windows and reflections in the glass"
            case "whale":
                sceneName = "Blue Passage"
                description = isChinese ? "蓝鲸从深海靠近，又游入暗处" : "A blue whale rises into the light and slips away"
            case "snow":
                sceneName = "Silent Snow"
                description = isChinese ? "雪压竹枝，庭院留痕" : "Bamboo bends under snow in a quiet courtyard"
            default:
                sceneName = scene.capitalized
                description = isChinese ? "固定字符网格 · 灰阶" : "Grayscale · Fixed ASCII grid"
            }
            let name = "ASCII Bloom · " + (isChinese ? title : sceneName)
            let choice = Choice(id: id, provider: provider, identifier: scene,
                                name: name, localizedDescription: description, thumbnail: image)
            items.append(Item(id: id, localizedName: name, thumbnail: image, choice: choice, sortOrder: items.count))
        }
        #if BLOOM_PROBE
        guard items.count == BloomScenes().count else { return nil }
        #endif
        guard !items.isEmpty else { return nil }
        let panel = Panel(groups: [Section(items: items)])
        let encoder = NSKeyedArchiver(requiringSecureCoding: true)
        try encoder.encodeEncodable(Catalog(desktop: panel, screenSaver: panel),
                                    forKey: "WallpaperSettingsViewModels")
        encoder.finishEncoding()
        let decoder = try NSKeyedUnarchiver(forReadingFrom: encoder.encodedData)
        decoder.requiresSecureCoding = true
        decoder.decodingFailurePolicy = .setErrorAndReturn
        defer { decoder.finishDecoding() }
        let object = type.init(coder: decoder)
        if let error = decoder.error { throw error }
        return object
    }
}

// Keep private request types out of the renderer. Missing fields are optional,
// and a preview's state must never override that of the active desktop.
private func field(_ name: String, _ root: Any, depth: Int = 4) -> Any? {
    guard depth > 0 else { return nil }
    let m = Mirror(reflecting: root)
    for c in m.children where c.label == name { return c.value }
    for c in m.children.prefix(20) {
        let style = Mirror(reflecting: c.value).displayStyle
        if style == .struct || style == .optional || style == .tuple || style == .enum {
            if let value = field(name, c.value, depth: depth-1) { return value }
        }
    }
    return nil
}
private func tokenUUID(_ t: Any, _ remaining: Int = 4) -> String? {
    if let uuid = t as? UUID { return uuid.uuidString }
    guard remaining > 0 else { return nil }
    for c in Mirror(reflecting:t).children.prefix(5) {
        if let v = tokenUUID(c.value, remaining-1) { return v }
    }
    return nil
}
private func unpack(_ token: Any?, _ message: Any?) -> [AnyHashable:Any] {
    var result: [String:Any] = [:]
    if let token, let uuid = tokenUUID(token) { result["token"] = uuid }
    guard let message else { return result }
    if let dest = field("destination", message) {
        if let size = field("size",dest) as? CGSize {
            result["width"] = size.width
            result["height"] = size.height
        }
        result["scale"] = field("scaleFactor",dest) as? CGFloat
        result["display"] = field("directDisplayID",dest) as? UInt32
    }
    if let descriptor = field("descriptor",message),
       let data = field("configuration",descriptor) as? Data, data.count <= 64 {
        result["scene"] = String(data:data,encoding:.utf8)
    }
    result["preview"] = field("isPreview", message) as? Bool
    for name in ["activityState", "presentationMode"] {
        if let val = field(name, message) {
            let value = String(describing: val).split(separator:"(").first.map(String.init) ?? ""
            if ["locked","idle","default","active","suspended","inactive"].contains(value) {
                result[name] = value
            }
        }
    }
    return result
}

#if BLOOM_PROBE
@main struct WireTest {
    static func main() throws {
        guard BloomLoad(), let model = try Catalog.encode() else {
            print("WallpaperExtensionKit model unavailable")
            exit(2)
        }
        print("Picker model", type(of: model))
        exit(BloomProbe(model))
    }
}
#else
private struct Listener: AppExtensionConfiguration {
    func accept(connection: NSXPCConnection) -> Bool {
        guard let model = try? Catalog.encode() else { return false }
        return BloomAccept(connection,model,unpack)
    }
}
@main final class WallpaperProvider: NSObject, AppExtension {
    override required init() {
        super.init()
        _ = BloomLoad()
    }
    var configuration: some AppExtensionConfiguration { Listener() }
}
#endif
