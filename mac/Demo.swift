struct Demo {
    enum Phase { case idle, check, skip, rec, save, done, stopped }
    var phase = Phase.idle
    var index = 1, total = 1, saved = 0, skipped = 0, seconds = 0
    var dedup = true, manual = false
    var active: Bool { [.check,.skip,.rec,.save].contains(phase) }
    mutating func start(_ count:Int, _ unique:Bool) {
        self = Demo(phase:.check,total:min(99,max(1,count)),dedup:unique)
    }
    mutating func tick() {
        switch phase {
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
