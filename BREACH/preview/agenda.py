"""Single-file viewer for minute snapshots rendered by the firmware."""
import base64
import csv
import json
import sys
from pathlib import Path

out, work = map(Path, sys.argv[1:])
with (out / 'after.csv').open() as stream:
    rows = list(csv.DictReader(stream))
frames = []
for hour in range(24):
    data = (work / f'room-{hour:02}.png').read_bytes()
    assert data.startswith(b'\x89PNG') and len(data) > 200
    frames.append('data:image/png;base64,' + base64.b64encode(data).decode())
names = {
    'fish':'喂鱼','water':'浇花','fridge':'找点心','sofa':'坐在沙发上','curtain':'拉窗帘',
    'paint':'画画','dress':'换衣服','secret':'打开暗格','decor':'布置小屋','knock':'敲玻璃',
    'spy':'探头','blush':'害羞','show':'展示宝贝','explain':'解释动作','snow':'画笑脸',
    'sulk':'闹脾气','loss':'游戏失利','reunion':'重逢','photo':'看相片','cinema':'玩场记板',
    'vinyl':'拨唱片','listen':'听唱片','stars':'放星光','wait':'等你','welcome':'欢迎回来',
    'rain':'看窗外','pillow':'抱枕头','brace':'扶住桌腿','ceiling':'倒挂','nap':'打盹',
    'watch':'望着房间发呆', 'roam':'在房间里散步', 'window':'去窗边望望', 'inspect':'凑近看看',
    'hunt':'追逐跳跃', 'nest':'爬上床、钻进被窝', 'sleep':'在被窝里睡觉', 'startle':'受了一惊',
    'flee':'跑开', 'hide':'躲起来歇一会', 'computer':'去电脑桌前玩游戏', 'lamp':'拉台灯',
    'storage':'翻找收藏箱', 'game':'玩游戏摆件', 'read':'读书', 'sort':'整理文件',
    'unbox':'拆盒子', 'glass':'贴近玻璃画心', 'climb':'爬边框', 'push':'挪凳子',
    'tidy':'收拾房间', 'stash':'把宝贝藏到床下', 'retrieve':'找回宝贝'
}
actions = []
j = 0
for minute in range(1440):
    while j+1 < len(rows) and float(rows[j+1]['second']) <= minute*60:
        j += 1
    actions.append(rows[j]['action'])
assert set(actions) <= names.keys()
periods = [
    (420, 540, '晨起', 'window', '醒来先去窗边看看，再到房间里走走。'),
    (540, 720, '上午', 'computer', '更喜欢坐在电脑前，离开桌子后常去看窗外。'),
    (720, 840, '午间', 'sleep', '偏爱安静的活动。12:30 左右上床小睡，12:35 起床。'),
    (840, 1080, '下午', 'game', '精力足时喜欢追逐，翻过收藏箱再玩一件摆件。'),
    (1080, 1380, '傍晚', 'read', '天暗了会拉灯，更愿意读书、听音乐或整理小屋。'),
    (1380, 1440, '夜里', 'sleep', '做完手头的事就关灯上床，睡到次日 7 点。'),
]
links = []
for a,b,label,action,note in periods:
    first = 751 if a==720 else a
    target = next((m for m in range(first,b) if actions[m]==action),first)
    links.append([a,b,label,target,note])
    print(f'{label} {target//60:02}:{target%60:02} {names[actions[target]]}')
template = Path(__file__).with_suffix('.html.in').read_text()
result = template.replace('/*DATA*/', json.dumps([names,actions,links,frames], ensure_ascii=False))
(out / '隙的一天.html').write_text(result)
