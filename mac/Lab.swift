import SwiftUI
import AVKit

let pixels = 320*180
func stamp(_ i:Int) -> String { String(format:"%02d:%02d.%d",i/300,i/5%60,i%5*2) }
enum Problem: LocalizedError {
    case message(String)
    var errorDescription:String? { switch self {case .message(let text): return text} }
}
func ffmpeg() throws -> URL {
    let paths = [NSHomeDirectory()+"/.local/bin/ffmpeg","/opt/homebrew/bin/ffmpeg","/usr/local/bin/ffmpeg","/usr/bin/ffmpeg"]
    guard let bin=paths.first(where:{FileManager.default.isExecutableFile(atPath:$0)}) else {
        throw Problem.message("未找到 FFmpeg，请检查安装路径。")
    }
    return URL(fileURLWithPath:bin)
}
func decode(_ url:URL) throws -> Data {
    let p=Process(), pipe=Pipe()
    p.executableURL=try ffmpeg()
    p.arguments=["-v","error","-nostdin","-protocol_whitelist","file,pipe","-i",url.path,"-map","0:v:0","-an","-vf","setpts=PTS-STARTPTS,fps=60,select='not(mod(n,12))',scale=320:180:force_original_aspect_ratio=decrease,pad=320:180:(ow-iw)/2:(oh-ih)/2,format=gray","-fps_mode","passthrough","-frames:v","4450","-f","rawvideo","pipe:1"]
    p.standardOutput=pipe
    try p.run()
    let data=pipe.fileHandleForReading.readDataToEndOfFile()
    p.waitUntilExit()
    guard p.terminationStatus==0, data.count>=pixels, data.count%pixels==0 else {
        throw Problem.message("无法解码，请选取可播放的本地视频。")
    }
    return data
}
let stages = ["游戏主菜单","综合菜单","CFN","我的回放","观看回放","对阵画面","第一回合","回放数据栏","重新播放高亮","结束回放高亮","返回列表"]
struct Timeline {
    var times=[Int32](repeating:-1,count:stages.count)
    init(_ data:Data=Data()){
        if !data.isEmpty {
            data.withUnsafeBytes{scanFlow($0.bindMemory(to:UInt8.self).baseAddress,Int32(data.count/pixels),&times)}
        }
    }
    var cut:Range<Int>? {
        let start=Int(times[5]),hud=Int(times[7]),end=Int(times[8])
        guard start>=0,hud>start,hud-start<150,end>hud+99 else{return nil}
        return max(0,start-2)..<(end-3)
    }
    var summary:String {
        guard let c=cut else{return "未找到完整的对阵、数据栏和结束菜单，可手动选择样本。"}
        return "建议保留 "+stamp(c.lowerBound)+" – "+stamp(c.upperBound)+"，请核对流程节点。"
    }
    func save(_ url:URL,_ dest:URL)throws{
        guard let c=cut else{throw Problem.message("缺少完整回放区间")}
        let p=Process()
        p.executableURL=try ffmpeg()
        let tmp=dest.deletingLastPathComponent().appendingPathComponent(UUID().uuidString+".mp4")
        defer{try? FileManager.default.removeItem(at:tmp)}
        p.arguments=["-nostdin","-v","error","-n","-protocol_whitelist","file,pipe","-ss",String(Double(c.lowerBound)/5),"-i",url.path,"-t",String(Double(c.count)/5),"-map","0:v:0","-map","0:a:0","-c:v","libx264","-preset","veryfast","-crf","17","-c:a","aac","-b:a","192k","-movflags","+faststart",tmp.path]
        try p.run();p.waitUntilExit()
        guard p.terminationStatus==0 else{throw Problem.message("导出失败，请检查音轨和磁盘空间。")}
        try FileManager.default.moveItem(at:tmp,to:dest)
    }
}

struct Result {
    var scores:[Int32]
    var stop:Int
}
func analyze(_ data:Data,_ ref:Data) throws -> Result {
    guard ref.count==pixels,ref.withUnsafeBytes({ bytes in
        let ptr=bytes.bindMemory(to:UInt8.self).baseAddress
        return score(ptr,ptr)==100
    }) else { throw Problem.message("样本无效或画面中央细节不足，请重新选取。") }
    let n=data.count/pixels
    var scores=[Int32](repeating:0,count:n)
    let stop=data.withUnsafeBytes { f in ref.withUnsafeBytes { r in
        scanEnd(f.bindMemory(to:UInt8.self).baseAddress, Int32(n), r.bindMemory(to:UInt8.self).baseAddress, &scores)
    }}
    return Result(scores:scores,stop:Int(stop))
}
func sample(_ data:Data,_ i:Int) -> Data { data.subdata(in:i*pixels..<(i+1)*pixels) }

@MainActor final class Lab:ObservableObject {
    @Published var data=Data()
    @Published var index=0
    @Published var result:Result?
    @Published var busy=false
    @Published var filename="尚未打开视频"
    @Published var note="打开本地视频，或先试用内置演示。"
    @Published var label="未选择"
    var ref=Data()
    let player=AVPlayer()
    var last:Int {max(0,data.count/pixels-1)}
    func jump(_ i:Int){
        player.pause()
        index=min(last,max(0,i))
        player.seek(to:CMTime(value:Int64(index),timescale:5),toleranceBefore:.zero,toleranceAfter:.zero)
    }
    func pick(_ isRef:Bool){
        let panel=NSOpenPanel()
        panel.allowedContentTypes=isRef ? [.data] : [.movie]
        guard panel.runModal() == .OK, let url=panel.url else{return}
        if isRef {
            do {
                let bytes=try Data(contentsOf:url,options:.mappedIfSafe)
                guard bytes.count==pixels else{throw Problem.message("请选择 320×180 的 finish.gray 文件。")}
                run(bytes,url.lastPathComponent)
            }catch{note=error.localizedDescription}
        } else {open(url)}
    }
    @Published var timeline=Timeline()
    var source:URL?
    func saveMatch(){
        guard let url=source else{return}
        let panel=NSOpenPanel()
        panel.canChooseDirectories=true;panel.canChooseFiles=false;panel.prompt="保存比赛到此"
        guard panel.runModal() == .OK,let folder=panel.url else{return}
        let dest=folder.appendingPathComponent("SF6_Spark-"+UUID().uuidString.prefix(8)+".mp4")
        let t=timeline
        busy=true;note="正在导出单场 MP4…"
        Task {
            defer{busy=false}
            do{
                try await Task.detached{try t.save(url,dest)}.value
                note="已保存 "+dest.lastPathComponent
                NSWorkspace.shared.activateFileViewerSelecting([dest])
            }catch{note=error.localizedDescription}
        }
    }
    func open(_ url:URL, demo:Bool=false){
        player.pause()
        busy=true
        note="正在提取画面，每秒 5 帧…"
        Task {
            do{
                let frames=try await Task.detached{try decode(url)}.value
                timeline=await Task.detached{Timeline(frames)}.value
                source=url
                data=frames
                filename=url.lastPathComponent
                result=nil
                player.replaceCurrentItem(with:AVPlayerItem(url:url))
                jump(demo ? 155 : (timeline.cut?.lowerBound ?? max(0,last-10)))
                busy=false
                note=timeline.summary
                if demo {run(sample(data,index),"演示 · 00:31.0")}
                else if label.hasPrefix("演示"){ref=Data();label="未选择"}
            }catch{busy=false;note=error.localizedDescription}
        }
    }
    func run(_ bytes:Data,_ name:String){
        busy=true
        let input=data
        Task {
            defer{busy=false}
            do{
                let r=try await Task.detached{try analyze(input,bytes)}.value
                ref=bytes;label=name;result=r
                switch r.stop {
                case -3: note="已达到 Windows 录制时限，未触发停录。"
                case -2: note="开始 12 秒内未检测到有效画面。"
                case -1: note="未触发。请检查样本和菜单持续时间。"
                default: note="模拟停录于 "+stamp(r.stop)+"，请回看是否为整场结束。";jump(r.stop)
                }
            }catch{note=error.localizedDescription}
        }
    }
    func export(){
        guard let r=result else{return}
        let panel=NSOpenPanel()
        panel.canChooseDirectories=true;panel.canChooseFiles=false;panel.prompt="导出至此"
        guard panel.runModal() == .OK,let folder=panel.url else{return}
        do{
            let dest=folder.appendingPathComponent("SF6-"+UUID().uuidString.prefix(8))
            try FileManager.default.createDirectory(at:dest,withIntermediateDirectories:false)
            try ref.write(to:dest.appendingPathComponent("finish.gray"))
            var csv="time_seconds,similarity_percent,stop\n"
            for (i,s) in r.scores.enumerated(){csv+="\(i/5).\(i%5*2),\(s),\(i==r.stop ? 1:0)\n"}
            try csv.write(to:dest.appendingPathComponent("scores.csv"),atomically:true,encoding:.utf8)
            NSWorkspace.shared.open(dest)
        }catch{note=error.localizedDescription}
    }
}
struct Preview:NSViewRepresentable {
    let player:AVPlayer
    func makeNSView(context:Context)->AVPlayerView {
        let view=AVPlayerView()
        view.player=player; view.controlsStyle = .none
        return view
    }
    func updateNSView(_ view:AVPlayerView,context:Context){}
}
struct Panel:View {
    @StateObject private var m=Lab()
    var body:some View {
        VStack(alignment:.leading,spacing:16){
            HStack {
                Image(systemName:"film.stack").foregroundColor(.mint).font(.title)
                Text("回放模拟器").font(.title.bold())
                Text("0.3  /  离线").foregroundColor(.secondary)
                Spacer()
                Menu("流程节点"){
                    ForEach(stages.indices,id: \.self){i in
                        let t=Int(m.timeline.times[i])
                        Button(stages[i]+"   "+(t<0 ? "未识别":stamp(t))){m.jump(t)}.disabled(t<0)
                    }
                }.fixedSize().disabled(m.data.isEmpty)
                Button("导出比赛…"){m.saveMatch()}.disabled(m.timeline.cut==nil)
                Button("内置演示"){if let url=Bundle.main.url(forResource:"demo",withExtension:"mp4"){m.open(url,demo:true)}}
                Button("打开视频…"){m.pick(false)}.keyboardShortcut("o").buttonStyle(.borderedProminent)
            }
            HStack(spacing:18){
                ZStack{
                    Color.black
                    if m.data.isEmpty {
                        VStack(spacing:12){
                            Image(systemName:"film").font(.largeTitle)
                            Text("选择本地回放视频").font(.headline)
                            Text("建议使用 H.264 MP4").foregroundColor(.secondary)
                        }
                    }else{Preview(player:m.player)}
                }.aspectRatio(16/9,contentMode:.fit).cornerRadius(10)
                VStack(alignment:.leading,spacing:12){
                    Text("结束菜单样本").font(.headline)
                    Text(m.label).lineLimit(1).truncationMode(.middle).foregroundColor(.secondary)
                    Button("用当前帧模拟"){m.run(sample(m.data,m.index),m.filename+" · "+stamp(m.index))}.buttonStyle(.borderedProminent)
                    Button("复用上次样本"){m.run(m.ref,m.label)}.disabled(m.ref.isEmpty)
                    Button("载入 finish.gray…"){m.pick(true)}
                    Divider()
                    if let r=m.result {
                        Text("当前匹配度").foregroundColor(.secondary)
                        Text("\(r.scores[m.index])%").font(.largeTitle.monospacedDigit()).foregroundColor(.mint)
                        if r.stop>=0{Button("定位停录点  "+stamp(r.stop)){m.jump(r.stop)}}
                    }
                    Button("导出样本与 CSV…"){m.export()}.disabled(m.result==nil)
                }.frame(width:190,alignment:.leading).disabled(m.data.isEmpty)
            }
            HStack {
                Text(m.filename).lineLimit(1).truncationMode(.middle)
                Spacer()
                Button("− 0.2 秒"){m.jump(m.index-1)}.keyboardShortcut(.leftArrow,modifiers:[])
                Text(stamp(m.index)+" / "+stamp(m.last)).monospacedDigit()
                Button("+ 0.2 秒"){m.jump(m.index+1)}.keyboardShortcut(.rightArrow,modifiers:[])
            }
            if let r=m.result{
                Canvas{ctx,size in
                    let dx=size.width/CGFloat(max(1,r.scores.count-1))
                    var line=Path()
                    for (i,s) in r.scores.enumerated(){
                        let p=CGPoint(x:dx*CGFloat(i),y:size.height*(1-CGFloat(s)/100))
                        if i==0{line.move(to:p)}else{line.addLine(to:p)}
                    }
                    ctx.stroke(line,with:.color(.mint),lineWidth:1.5)
                    ctx.fill(Path(CGRect(x:0,y:size.height*0.22,width:size.width,height:1)),with:.color(.orange))
                    ctx.fill(Path(CGRect(x:dx*CGFloat(m.index),y:0,width:2,height:size.height)),with:.color(.white))
                }.frame(height:52).background(Color.black.opacity(0.3))
            }
            Slider(value:Binding(get:{Double(m.index)},set:{m.jump(Int($0))}),in:0...Double(max(1,m.last)),step:1).disabled(m.data.isEmpty)
            HStack{
                if m.busy{ProgressView().controlSize(.small)}
                Text(m.note).foregroundColor(.mint)
                Spacer()
                Text("5 帧/秒 · 阈值 78%").foregroundColor(.secondary)
            }
        }.padding(24).frame(minWidth:840,minHeight:610).disabled(m.busy).preferredColorScheme(.dark).tint(.mint)
    }
}
@main struct ReplayLab:App {
    init(){
        let args=CommandLine.arguments
        if args.count==4 && args[1]=="--export"{
            do{
                let url=URL(fileURLWithPath:args[2])
                let t=Timeline(try decode(url))
                for (s,i) in zip(stages,t.times){print(s,i<0 ? "未识别":stamp(Int(i)))}
                print(t.summary)
                try t.save(url,URL(fileURLWithPath:args[3]))
                exit(0)
            }catch{print(error);exit(1)}
        }
        if CommandLine.arguments.contains("--test"){
            do{
                let data=try decode(Bundle.main.url(forResource:"demo",withExtension:"mp4")!)
                let r=try analyze(data,sample(data,155))
                print("samples",r.scores.count,"brief",r.scores[111],"stop",r.stop)
                guard Timeline(data).cut==nil,r.stop==152, r.scores[111]>=78,try analyze(Data(repeating:0,count:100*pixels),sample(data,155)).stop == -2 else{exit(1)}
                exit(0)
            }catch{print(error);exit(1)}
        }
        NSApplication.shared.setActivationPolicy(.regular)
        NSApplication.shared.activate(ignoringOtherApps:true)
    }
    var body:some Scene{Window("街霸 6  ·  回放模拟器",id:"main"){Panel()}.defaultSize(width:940,height:680)}
}
