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
        d.start(3,true,automatic:true)
        for phase in [Demo.Phase.steam,.title,.home,.menu,.cfn,.replays,.mine] {
            assert(d.phase == phase && d.active)
            var cancelled = d
            cancelled.stop()
            cancelled.tick()
            assert(cancelled.phase == .stopped)
            d.tick()
        }
        assert(d.phase == .check)
        for _ in 0..<24 { d.tick() }
        assert(d.phase == .done && d.saved==2 && d.skipped==1)
        print("Preview checks passed")
    }
}
