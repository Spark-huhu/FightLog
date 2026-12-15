@main struct Check {
    static func main() {
        var d = Demo()
        for n in [1,5,99] {
            for unique in [true,false] {
                d.start(n,unique)
                for _ in 0..<n*8 { d.tick() }
                assert(d.phase == .done && d.saved+d.skipped == n)
                assert(d.skipped == (unique && n>1 ? 1 : 0))
            }
        }
        d.start(5,true)
        d.tick()
        d.tick()
        assert(d.seconds == 1)
        d.finish()
        d.tick()
        assert(d.phase == .done && d.saved == 1)
        d.start(3,true)
        d.tick()
        d.stop()
        d.tick()
        assert(d.phase == .stopped && d.saved == 0)
        print("Preview checks passed")
    }
}
