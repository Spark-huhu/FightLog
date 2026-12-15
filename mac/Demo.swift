struct Demo {
    enum Phase { case idle, steam, title, home, menu, cfn, replays, mine, check, skip, rec, save, done, stopped }
    var phase = Phase.idle
    var index = 1, total = 1, saved = 0, skipped = 0, seconds = 0
    var dedup = true, manual = false
    var active: Bool { ![.idle,.done,.stopped].contains(phase) }
    mutating func start(_ count:Int, _ unique:Bool, automatic:Bool = false) {
        self = Demo(phase:automatic ? .steam : .check,total:min(99,max(1,count)),dedup:unique)
    }
    mutating func tick() {
        switch phase {
        case .steam: phase = .title
        case .title: phase = .home
        case .home: phase = .menu
        case .menu: phase = .cfn
        case .cfn: phase = .replays
        case .replays: phase = .mine
        case .mine: phase = .check
        case .check:
            if dedup && index == 2 { skipped += 1; phase = .skip }
            else { seconds = 0; phase = .rec }
        case .rec:
            seconds += 1
            if seconds == 6 { phase = .save }
        case .save,.skip:
            if phase == .save { saved += 1 }
            if index == total || manual { phase = .done }
            else { index += 1; phase = .check; seconds = 0 }
        default: break
        }
    }
    mutating func finish() {
        if phase == .rec { manual = true; phase = .save }
    }
    mutating func stop() {
        if active { phase = .stopped }
    }
}
