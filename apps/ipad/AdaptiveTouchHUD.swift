import SwiftUI

// Adaptive Touch HUD (sd-hud-bundle integration, 2.7).
//
// Layouts are normalized to the safe area (x/y = centre,
// size = diameter as a fraction of the shorter safe-area
// dimension), stored independently per mode and autosaved to
// UserDefaults after every editor change. Every control owns
// its own DragGesture, so touches are tracked independently:
// FIRE can stay held with one finger while a second finger
// drags the camera on the game view (simultaneousGesture in
// ContentView) and a third drives the stick. Releasing or
// cancelling a touch only releases that control.
//
// Mode is derived from real game state, never set by the HUD
// alone: driving -> vehicle, aim stance -> aiming, else
// on-foot. Buttons call the same PlayableInputModel actions
// the old fixed cluster used; the Combo button holds the real
// combo chain and Ziel is the lock-on combat stance. There is
// no gun system in the game yet, so no button pretends to
// shoot and reload/weapon buttons are not faked here.
//
// Full-repair pass (Teil B): opening/closing the editor and
// switching mode release every held touch (a button held while
// the editor opened stayed pressed forever), sliding a finger
// far off a hold button cancels it, the vehicle stick passes
// its Y axis as gas/brake again (it was zeroed, so stick
// throttle was dead), sprint/turbo toggle no longer carries
// across modes, critical controls cannot be hidden into a
// soft-lock, controls are clamped inside the safe area with a
// minimum touch diameter, layout saves are debounced instead
// of written every drag frame, and the Story button is a
// cancellable pulse (fast double-tap to skip works).

enum HUDMode: String, CaseIterable, Codable {
    case onFoot = "on_foot"
    case vehicle
    case aiming

    var label: String {
        switch self {
        case .onFoot: return "Zu Fuß"
        case .vehicle: return "Fahrzeug"
        case .aiming: return "Zielen"
        }
    }
}

struct HUDControlLayout: Codable, Identifiable, Equatable {
    var id: String
    var x: Double
    var y: Double
    var size: Double
    var opacity: Double
    var visible: Bool
}

final class HUDLayoutStore: ObservableObject {
    @Published var layouts: [String: [HUDControlLayout]]

    private static let defaultsKey = "sdie.hud.layouts.v1"
    private var saveWorkItem: DispatchWorkItem?

    /// Controls that must never be hidden: hiding the stick,
    /// aim-exit or car-exit soft-locks the player with no way
    /// back except the editor.
    static let criticalIds: Set<String> = [
        "move", "steer", "aim", "exit",
    ]

    init() {
        if let data = UserDefaults.standard.data(
                forKey: Self.defaultsKey),
           let decoded = try? JSONDecoder().decode(
                [String: [HUDControlLayout]].self, from: data),
           !decoded.isEmpty {
            // Merge over defaults so new controls appear after
            // an update instead of vanishing from saved layouts.
            var merged = Self.defaultLayouts
            for (mode, controls) in decoded {
                // uniquingKeysWith: duplicate ids in a saved
                // layout must not crash (uniqueKeysWithValues
                // traps), and values are sanitized below.
                var byId = Dictionary(
                    controls.map { ($0.id, Self.sanitized($0)) },
                    uniquingKeysWith: { first, _ in first })
                merged[mode] = (merged[mode] ?? []).map {
                    byId.removeValue(forKey: $0.id) ?? $0
                }
            }
            layouts = merged
        } else {
            layouts = Self.defaultLayouts
        }
    }

    /// Clamp persisted values: a corrupt/old layout with NaN,
    /// negative size or off-screen centre must never produce
    /// invalid frames (negative diameter crashes layout).
    static func sanitized(_ c: HUDControlLayout) -> HUDControlLayout {
        func clamp(_ v: Double, _ lo: Double, _ hi: Double,
                   _ fallback: Double) -> Double {
            v.isFinite ? min(hi, max(lo, v)) : fallback
        }
        var out = c
        out.x = clamp(c.x, 0, 1, 0.5)
        out.y = clamp(c.y, 0, 1, 0.5)
        out.size = clamp(c.size, 0.05, 0.30, 0.09)
        // 0.05 opacity was an invisible but active button.
        out.opacity = clamp(c.opacity, 0.15, 1, 0.75)
        if criticalIds.contains(c.id) {
            out.visible = true
        }
        return out
    }

    func controls(for mode: HUDMode) -> [HUDControlLayout] {
        layouts[mode.rawValue] ?? []
    }

    func update(mode: HUDMode, id: String,
                _ change: (inout HUDControlLayout) -> Void) {
        guard var controls = layouts[mode.rawValue],
              let index = controls.firstIndex(where: { $0.id == id })
        else { return }
        change(&controls[index])
        controls[index] = Self.sanitized(controls[index])
        layouts[mode.rawValue] = controls
        save()
    }

    func reset(mode: HUDMode) {
        layouts[mode.rawValue] =
            Self.defaultLayouts[mode.rawValue] ?? []
        save()
    }

    func resetAll() {
        layouts = Self.defaultLayouts
        save()
    }

    /// Debounced autosave: editor drags/sliders call update()
    /// every frame, and encoding + writing UserDefaults at
    /// 60 Hz for a layout tweak is pure waste.
    private func save() {
        saveWorkItem?.cancel()
        let work = DispatchWorkItem { [weak self] in
            guard let self else { return }
            if let data = try? JSONEncoder().encode(self.layouts) {
                UserDefaults.standard.set(
                    data, forKey: Self.defaultsKey)
            }
        }
        saveWorkItem = work
        DispatchQueue.main.asyncAfter(
            deadline: .now() + 0.25, execute: work)
    }

    // Defaults adapted from sd-hud-bundle/controls.json, plus
    // the existing real actions (Block/Ausweichen/Laufen/Story/
    // Stadt) so nothing from the old cluster is lost.
    static let defaultLayouts: [String: [HUDControlLayout]] = [
        HUDMode.onFoot.rawValue: [
            .init(id: "move", x: 0.14, y: 0.80, size: 0.20,
                  opacity: 0.55, visible: true),
            .init(id: "story", x: 0.93, y: 0.27, size: 0.075,
                  opacity: 0.72, visible: true),
            .init(id: "interact", x: 0.92, y: 0.42, size: 0.085,
                  opacity: 0.78, visible: true),
            .init(id: "aim", x: 0.80, y: 0.42, size: 0.09,
                  opacity: 0.72, visible: true),
            .init(id: "punch", x: 0.88, y: 0.58, size: 0.105,
                  opacity: 0.78, visible: true),
            .init(id: "block", x: 0.77, y: 0.58, size: 0.09,
                  opacity: 0.72, visible: true),
            .init(id: "run", x: 0.66, y: 0.58, size: 0.085,
                  opacity: 0.72, visible: true),
            .init(id: "district", x: 0.56, y: 0.58, size: 0.08,
                  opacity: 0.65, visible: true),
            .init(id: "fire", x: 0.88, y: 0.79, size: 0.135,
                  opacity: 0.86, visible: true),
            .init(id: "jump", x: 0.76, y: 0.79, size: 0.095,
                  opacity: 0.72, visible: true),
            .init(id: "dodge", x: 0.65, y: 0.79, size: 0.09,
                  opacity: 0.72, visible: true),
        ],
        HUDMode.vehicle.rawValue: [
            .init(id: "steer", x: 0.14, y: 0.80, size: 0.21,
                  opacity: 0.55, visible: true),
            .init(id: "exit", x: 0.92, y: 0.42, size: 0.09,
                  opacity: 0.80, visible: true),
            .init(id: "handbrake", x: 0.88, y: 0.58, size: 0.09,
                  opacity: 0.72, visible: true),
            .init(id: "turbo", x: 0.76, y: 0.58, size: 0.085,
                  opacity: 0.72, visible: true),
            .init(id: "accelerate", x: 0.88, y: 0.79, size: 0.14,
                  opacity: 0.82, visible: true),
            .init(id: "brake", x: 0.72, y: 0.82, size: 0.115,
                  opacity: 0.76, visible: true),
        ],
        HUDMode.aiming.rawValue: [
            .init(id: "move", x: 0.14, y: 0.80, size: 0.20,
                  opacity: 0.55, visible: true),
            .init(id: "block", x: 0.88, y: 0.56, size: 0.09,
                  opacity: 0.72, visible: true),
            .init(id: "dodge", x: 0.76, y: 0.60, size: 0.09,
                  opacity: 0.72, visible: true),
            .init(id: "fire", x: 0.88, y: 0.79, size: 0.14,
                  opacity: 0.88, visible: true),
            .init(id: "aim", x: 0.73, y: 0.82, size: 0.105,
                  opacity: 0.78, visible: true),
            .init(id: "punch", x: 0.61, y: 0.82, size: 0.095,
                  opacity: 0.76, visible: true),
        ],
    ]
}

struct AdaptiveTouchHUD: View {
    @ObservedObject var input: PlayableInputModel
    @Binding var editorVisible: Bool
    @StateObject private var store = HUDLayoutStore()
    @State private var pressed: Set<String> = []
    @State private var cancelled: Set<String> = []
    @State private var storyWorkItem: DispatchWorkItem?
    @State private var stickOffset = CGSize.zero
    @State private var editMode: HUDMode = .onFoot
    @State private var selectedId: String?
    @State private var dragStart: [String: CGPoint] = [:]

    private var mode: HUDMode {
        if input.isDriving { return .vehicle }
        if input.isAiming { return .aiming }
        return .onFoot
    }

    var body: some View {
        GeometryReader { geo in
            let insets = geo.safeAreaInsets
            let safe = CGRect(
                x: insets.leading, y: insets.top,
                width: max(1, geo.size.width - insets.leading
                           - insets.trailing),
                height: max(1, geo.size.height - insets.top
                            - insets.bottom))
            ZStack {
                ForEach(store.controls(
                    for: editorVisible ? editMode : mode)) { control in
                    if editorVisible || control.visible {
                        controlView(control, safe: safe)
                    }
                }
                if editorVisible {
                    editorPanel
                }
            }
            .frame(width: geo.size.width, height: geo.size.height)
        }
        .onDisappear { releaseAll() }
        .onChange(of: mode) { _, _ in releaseAll() }
        // Opening the editor disables play gestures; a button
        // held at that moment never got its onEnded and stayed
        // pressed (stuck gas/combo) behind the editor.
        .onChange(of: editorVisible) { _, _ in
            releaseAll()
            dragStart.removeAll()
            selectedId = nil
        }
    }

    // MARK: - Controls

    private func label(for id: String) -> (String, String) {
        switch id {
        case "move", "steer": return ("", "circle.dotted")
        case "punch": return ("Schlag", "hand.raised.fill")
        case "fire": return ("Combo", "bolt.fill")
        case "block": return ("Block", "shield.fill")
        case "dodge": return ("Ausweichen", "figure.roll")
        case "jump": return ("Springen", "arrow.up.circle.fill")
        case "run": return ("Laufen", "figure.run")
        case "interact":
            return (input.isDriving ? "Aussteigen" : "Einsteigen",
                    "car.fill")
        case "exit": return ("Aussteigen", "car.fill")
        case "story": return ("Story", "film.fill")
        case "district": return ("Stadt", "building.2.fill")
        case "aim": return ("Ziel", "scope")
        case "accelerate": return ("Gas", "chevron.up.circle.fill")
        case "brake": return ("Bremse", "chevron.down.circle.fill")
        case "handbrake": return ("Handbremse", "hand.raised.fill")
        case "turbo": return ("Turbo", "bolt.fill")
        default: return (id, "circle.fill")
        }
    }

    private func isActive(_ id: String) -> Bool {
        if pressed.contains(id) { return true }
        switch id {
        case "run", "turbo": return input.isRunning
        case "aim": return input.isAiming
        case "fire": return input.firePressed
        default: return false
        }
    }

    @ViewBuilder
    private func controlView(_ control: HUDControlLayout,
                             safe: CGRect) -> some View {
        // Minimum 44 pt touch target (smaller diameters from a
        // saved layout / split view were nearly untappable),
        // never larger than the safe area itself.
        let diameter = min(
            max(44, CGFloat(control.size)
                * min(safe.width, safe.height)),
            min(safe.width, safe.height))
        // Clamp the centre so the whole control stays inside
        // the safe area even if a saved layout puts it at an
        // edge (half-off-screen buttons were unreachable).
        let center = CGPoint(
            x: min(safe.maxX - diameter / 2,
                   max(safe.minX + diameter / 2,
                       safe.minX + CGFloat(control.x) * safe.width)),
            y: min(safe.maxY - diameter / 2,
                   max(safe.minY + diameter / 2,
                       safe.minY + CGFloat(control.y) * safe.height)))
        let (title, icon) = label(for: control.id)
        let active = isActive(control.id)
        ZStack {
            Circle()
                .fill(active ? Color.orange.opacity(0.9)
                             : Color.black.opacity(0.55))
            Circle()
                .stroke(editorVisible && selectedId == control.id
                        ? Color.yellow
                        : Color.white.opacity(0.55),
                        lineWidth: editorVisible
                            && selectedId == control.id ? 3 : 1.5)
            if control.id == "move" || control.id == "steer" {
                Circle()
                    .fill(Color.white.opacity(0.85))
                    .frame(width: diameter * 0.42,
                           height: diameter * 0.42)
                    .offset(stickOffset)
            } else {
                VStack(spacing: 2) {
                    Image(systemName: icon)
                        .font(.system(size: diameter * 0.30,
                                      weight: .bold))
                    if !title.isEmpty {
                        Text(title)
                            .font(.system(size: max(9, diameter * 0.15),
                                          weight: .bold))
                            .lineLimit(1)
                            .minimumScaleFactor(0.6)
                    }
                }
                .foregroundStyle(.white)
                .padding(4)
            }
        }
        .frame(width: diameter, height: diameter)
        // Hit-test the circle, not its square frame: corner
        // touches stole presses from neighbouring buttons.
        .contentShape(Circle())
        .opacity(editorVisible && !control.visible
                 ? 0.30 : control.opacity)
        .scaleEffect(active ? 1.07 : 1.0)
        .position(center)
        .gesture(editorGesture(control, safe: safe),
                 including: editorVisible ? .all : .none)
        .gesture(playGesture(control, diameter: diameter),
                 including: editorVisible ? .none : .all)
    }

    private func playGesture(_ control: HUDControlLayout,
                             diameter: CGFloat) -> some Gesture {
        DragGesture(minimumDistance: 0)
            .onChanged { value in
                if control.id == "move" || control.id == "steer" {
                    let radius = max(1, diameter * 0.34)
                    var dx = value.translation.width
                    // Steer stick Y is gas/brake (Playable reads
                    // throttle = -joystick.dy, buttons override).
                    // Zeroing it here killed stick throttle.
                    var dy = value.translation.height
                    let length = sqrt(dx * dx + dy * dy)
                    if length > radius && length > 0 {
                        dx *= radius / length
                        dy *= radius / length
                    }
                    stickOffset = CGSize(width: dx, height: dy)
                    var joyX = dx / radius
                    var joyY = dy / radius
                    if control.id == "steer" {
                        // Vehicle inputs have no deadzone in
                        // Playable: a resting finger offset must
                        // not creep the car or veer it.
                        if abs(joyX) < 0.08 { joyX = 0 }
                        if abs(joyY) < 0.08 { joyY = 0 }
                    }
                    input.joystick = CGVector(dx: joyX, dy: joyY)
                    pressed.insert(control.id)
                    return
                }
                if cancelled.contains(control.id) { return }
                // Sliding far off a hold button cancels it, so a
                // finger wandering to the camera area does not
                // keep gas/combo held invisibly.
                let slide = sqrt(
                    value.translation.width * value.translation.width
                    + value.translation.height
                    * value.translation.height)
                if pressed.contains(control.id)
                    && slide > diameter * 0.85 {
                    pressed.remove(control.id)
                    cancelled.insert(control.id)
                    setAction(control.id, down: false)
                    return
                }
                guard !pressed.contains(control.id) else { return }
                pressed.insert(control.id)
                setAction(control.id, down: true)
            }
            .onEnded { _ in
                let wasCancelled = cancelled.contains(control.id)
                pressed.remove(control.id)
                cancelled.remove(control.id)
                if control.id == "move" || control.id == "steer" {
                    stickOffset = .zero
                    input.joystick = .zero
                } else if !wasCancelled {
                    setAction(control.id, down: false)
                }
            }
    }

    private func editorGesture(_ control: HUDControlLayout,
                               safe: CGRect) -> some Gesture {
        DragGesture(minimumDistance: 0)
            .onChanged { value in
                selectedId = control.id
                if dragStart[control.id] == nil {
                    dragStart[control.id] = CGPoint(
                        x: control.x, y: control.y)
                }
                guard let start = dragStart[control.id] else { return }
                let half = CGFloat(control.size)
                    * min(safe.width, safe.height) / 2
                let minX = Double(half / safe.width)
                let minY = Double(half / safe.height)
                store.update(mode: editMode, id: control.id) {
                    $0.x = min(1 - minX, max(minX,
                        Double(start.x)
                        + Double(value.translation.width / safe.width)))
                    $0.y = min(1 - minY, max(minY,
                        Double(start.y)
                        + Double(value.translation.height / safe.height)))
                }
            }
            .onEnded { _ in dragStart[control.id] = nil }
    }

    private func setAction(_ id: String, down: Bool) {
        switch id {
        case "punch": input.punchPressed = down
        case "fire": input.firePressed = down
        case "block": input.blockPressed = down
        case "dodge": input.dodgePressed = down
        case "jump": input.jumpPressed = down
        case "interact", "exit": input.interactPressed = down
        case "accelerate": input.acceleratePressed = down
        case "brake": input.brakePressed = down
        case "handbrake": input.handbrakePressed = down
        case "story":
            // Cancellable pulse from the press: the old
            // release-timer cleared a fast second tap (skip)
            // before Playable ever saw its rising edge.
            if down {
                storyWorkItem?.cancel()
                input.storyPressed = true
                let work = DispatchWorkItem { [input] in
                    input.storyPressed = false
                }
                storyWorkItem = work
                DispatchQueue.main.asyncAfter(
                    deadline: .now() + 0.15, execute: work)
            }
        case "run", "turbo":
            if down { input.isRunning.toggle() }
        case "district":
            if down { input.districtRequest += 1 }
        case "aim":
            if down { input.isAiming.toggle() }
        default: break
        }
    }

    private func releaseAll() {
        for id in pressed
        where id != "move" && id != "steer" {
            setAction(id, down: false)
        }
        pressed.removeAll()
        cancelled.removeAll()
        stickOffset = .zero
        input.joystick = .zero
        // Clear every momentary input, not only tracked presses:
        // a gesture cancelled by a mode/editor switch may never
        // deliver onEnded for its button.
        input.firePressed = false
        input.punchPressed = false
        input.blockPressed = false
        input.dodgePressed = false
        input.jumpPressed = false
        input.interactPressed = false
        input.acceleratePressed = false
        input.brakePressed = false
        input.handbrakePressed = false
        // A pending story pulse must not fire into the next
        // mode/editor state after releaseAll.
        storyWorkItem?.cancel()
        storyWorkItem = nil
        input.storyPressed = false
        // Sprint/turbo is a shared toggle: it must not carry
        // across modes (turbo left on = Wei sprints after
        // exiting; sprint left on = instant turbo on entering).
        // isAiming is NOT cleared here: toggling it is what
        // triggers the mode change that calls releaseAll.
        input.isRunning = false
    }

    // MARK: - Editor

    private var selected: HUDControlLayout? {
        guard let selectedId else { return nil }
        return store.controls(for: editMode)
            .first { $0.id == selectedId }
    }

    private var editorPanel: some View {
        VStack(spacing: 10) {
            HStack(spacing: 8) {
                Text("Steuerung")
                    .font(.headline)
                    .foregroundStyle(.white)
                ForEach(HUDMode.allCases, id: \.self) { candidate in
                    Button(candidate.label) {
                        editMode = candidate
                        selectedId = nil
                        // A stale drag start from the other mode
                        // made the next drag jump.
                        dragStart.removeAll()
                    }
                    .font(.caption.bold())
                    .padding(.horizontal, 10)
                    .padding(.vertical, 6)
                    .background(editMode == candidate
                                ? Color.orange
                                : Color.white.opacity(0.18),
                                in: Capsule())
                    .foregroundStyle(.white)
                }
                Spacer()
                Button("Fertig") { editorVisible = false }
                    .font(.headline)
                    .foregroundStyle(.orange)
            }
            Text("Button antippen und ziehen. Größe und "
                 + "Transparenz unten, Speichern automatisch.")
                .font(.caption)
                .foregroundStyle(.white.opacity(0.8))
                .frame(maxWidth: .infinity, alignment: .leading)
            if let control = selected {
                HStack(spacing: 14) {
                    Text(label(for: control.id).0.isEmpty
                         ? control.id : label(for: control.id).0)
                        .font(.subheadline.bold())
                        .foregroundStyle(.white)
                        .frame(width: 90, alignment: .leading)
                    Text("Größe").foregroundStyle(.white)
                    Slider(value: Binding(
                        get: { control.size },
                        set: { value in
                            store.update(mode: editMode,
                                         id: control.id) {
                                $0.size = value
                            }
                        }), in: 0.05...0.24)
                    Text("Transparenz").foregroundStyle(.white)
                    Slider(value: Binding(
                        get: { control.opacity },
                        set: { value in
                            store.update(mode: editMode,
                                         id: control.id) {
                                $0.opacity = value
                            }
                        }), in: 0.15...1.0)
                    Toggle("Sichtbar", isOn: Binding(
                        get: { control.visible },
                        set: { value in
                            store.update(mode: editMode,
                                         id: control.id) {
                                $0.visible = value
                            }
                        }))
                        .foregroundStyle(.white)
                        .frame(width: 130)
                        // Stick/aim/exit can never be hidden
                        // (soft-lock); sanitized() enforces it.
                        .disabled(HUDLayoutStore.criticalIds
                            .contains(control.id))
                }
            }
            HStack(spacing: 12) {
                Button("Layout zurücksetzen") {
                    store.reset(mode: editMode)
                }
                Button("Alle zurücksetzen") { store.resetAll() }
                Spacer()
            }
            .font(.caption.bold())
            .foregroundStyle(.orange)
        }
        .padding(16)
        .background(Color.black.opacity(0.82),
                    in: RoundedRectangle(cornerRadius: 18))
        .overlay(RoundedRectangle(cornerRadius: 18)
            .stroke(Color.orange.opacity(0.6), lineWidth: 1))
        .padding(.horizontal, 24)
        .frame(maxWidth: 860)
        .frame(maxHeight: .infinity, alignment: .top)
        .padding(.top, 12)
        .onAppear { editMode = mode }
    }
}
