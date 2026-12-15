import SwiftUI

private let orange = Color(red:1,green:0.355,blue:0.115)
private let muted = Color(white:0.68)
private let panel = Color(white:0.122)
private let red = Color(red:1,green:0.25,blue:0.3)

struct Recorder: View {
    @State var demo = Demo()
    @State var batch = false
    @State var count = 5
    @State var unique = true
    @State var help = false
    @State var run = 0
    var lamp: Color {
        switch demo.phase {
        case .rec: return red
        case .done: return .green
        case .stopped,.skip: return .yellow
        default: return muted
        }
    }
    var status: String {
        switch demo.phase {
        case .idle: return "等待录制"
        case .check: return "检查回放"
        case .rec: return "REC"
        case .skip: return "已录过，跳过"
        case .save: return "正在封装"
        case .done: return demo.manual ? "已保存片段" : "录制完成"
        case .stopped: return "已中止"
        }
    }
    var header: some View {
        HStack(spacing:12) {
            Image("logo").resizable().frame(width:46,height:46)
            VStack(alignment:.leading,spacing:3) {
                Text("拳迹  FightLog").font(.system(size:21,weight:.bold))
                Text("街霸 6 自动回放录制助手").foregroundStyle(muted)
            }
            Spacer()
            VStack(alignment:.trailing,spacing:4) {
                Text("by Spark").font(.system(size:13,weight:.medium)).foregroundStyle(orange)
                Button { help.toggle() } label: {
                    Label("模拟预览",systemImage:"info.circle").padding(.horizontal,10).padding(.vertical,4)
                        .background(.white.opacity(0.07),in:Capsule())
                }.popover(isPresented:$help) {
                    Text("仅模拟界面，不会操作游戏、采集音频或写入文件。每场演示 6 秒。连录时第 2 条模拟已录回放。").frame(width:230).padding()
                }
            }
        }
    }
    var monitor: some View {
        VStack(spacing:14) {
            HStack {
                Circle().fill(lamp).frame(width:9,height:9).shadow(color:lamp.opacity(0.55),radius:4)
                Text(status).bold().foregroundStyle(lamp)
                Spacer()
                Text(demo.phase == .idle ? "1080p  /  60 FPS" : "第 \(demo.index) / \(demo.total) 条").monospacedDigit().foregroundStyle(muted)
            }
            Text(String(format:"00:%02d:%02d",demo.seconds/60,demo.seconds%60))
                .font(.system(size:54,weight:.medium,design:.rounded)).monospacedDigit()
            HStack(spacing:3) {
                ForEach(0..<60,id:\.self) { i in
                    Capsule().fill(i < demo.seconds*10 ? orange : Color(white:0.29))
                        .frame(height:i%5 == 0 ? 15 : 7)
                }
            }.frame(height:16)
            HStack {
                Label("新录 \(demo.saved) 场",systemImage:"film")
                Spacer()
                Label("跳过 \(demo.skipped) 场",systemImage:"forward.end")
            }.foregroundStyle(muted)
        }.padding(20).background(LinearGradient(colors:[Color(white:0.15),panel],startPoint:.topLeading,endPoint:.bottomTrailing),in:RoundedRectangle(cornerRadius:16))
         .overlay(RoundedRectangle(cornerRadius:16).stroke(.white.opacity(0.09)))
    }
    func begin() {
        if demo.active { demo.stop(); return }
        demo.start(batch ? count : 1,unique)
        run += 1
    }
    func resetStats() { if !demo.active { demo = Demo() } }
    var body: some View {
        VStack(spacing:19) {
            header
            monitor
            VStack(spacing:14) {
                HStack(spacing:4) {
                    ForEach([false,true],id:\.self) { many in
                        Button { batch = many; resetStats() } label: {
                            Label(many ? "连续录制" : "单场录制",systemImage:many ? "square.stack" : "play.rectangle")
                                .frame(maxWidth:.infinity).frame(height:36)
                                .foregroundStyle(batch == many ? .white : muted)
                                .background(batch == many ? Color(white:0.24) : .clear,in:RoundedRectangle(cornerRadius:8))
                                .contentShape(Rectangle())
                        }
                    }
                }.padding(4).background(panel,in:RoundedRectangle(cornerRadius:11))
                if batch {
                    HStack {
                        Text("检查条数")
                        Spacer()
                        Stepper("\(count) 条",value:$count,in:1...99).fixedSize().monospacedDigit()
                    }
                }
                HStack {
                    VStack(alignment:.leading,spacing:4) {
                        Text("自动跳过已录回放").fontWeight(.medium)
                        Text(batch ? "第 2 条模拟重复，跳过也计入检查条数" : "根据本地录制记录查重").font(.caption).foregroundStyle(muted)
                    }
                    Spacer()
                    Toggle("查重",isOn:$unique).labelsHidden().toggleStyle(.switch).tint(orange)
                }
            }.disabled(demo.active).onChange(of:count){_ in resetStats()}.onChange(of:unique){_ in resetStats()}
            Divider()
            HStack {
                Label("NVENC",systemImage:"cpu")
                Spacer()
                Label("仅游戏声音",systemImage:"speaker.wave.2")
                Spacer()
                Label("麦克风关闭",systemImage:"mic.slash")
            }.foregroundStyle(muted).font(.system(size:12))
            HStack {
                if demo.active {
                    Button("保存并结束"){demo.finish()}.disabled(demo.phase != .rec)
                        .keyboardShortcut(KeyEquivalent("\u{F70D}"),modifiers:[]).frame(width:105,height:48).background(panel,in:RoundedRectangle(cornerRadius:11))
                }
                Button(action:begin) {
                    HStack {
                        Image(systemName:demo.active ? "stop.fill" : "record.circle")
                        Text(demo.active ? "紧急停止" : "开始录制").fontWeight(.bold)
                        Text(demo.active ? "F12" : "F8").font(.caption.bold()).padding(4).background(.black.opacity(0.13),in:RoundedRectangle(cornerRadius:4))
                    }.font(.system(size:16)).frame(maxWidth:.infinity).frame(height:48)
                     .background(demo.active ? red : orange,in:RoundedRectangle(cornerRadius:11))
                     .foregroundStyle(Color.black).contentShape(Rectangle())
                }.keyboardShortcut(demo.active ? KeyEquivalent("\u{F70F}") : KeyEquivalent("\u{F70B}"),modifiers:[])
            }
            Text("模拟演示 · 每场 6 秒 · 不生成录像文件").font(.caption).foregroundStyle(muted)
        }.buttonStyle(.plain).padding(24).frame(width:464).background(Color(white:0.078))
         .preferredColorScheme(.dark).foregroundStyle(.white)
         .task(id:run) {
             while demo.active {
                 do { try await Task.sleep(nanoseconds:1_000_000_000) } catch { return }
                 if !Task.isCancelled { demo.tick() }
             }
         }
    }
}

@main struct FightLogPreview: App {
    var body: some Scene {
        Window("FightLog · 界面预览",id:"preview") {
            Recorder().onAppear { NSApp.activate(ignoringOtherApps:true) }
        }.windowResizability(.contentSize).windowStyle(.hiddenTitleBar)
    }
}
