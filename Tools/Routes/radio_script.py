"""Radio and intercom talk for operational incidents: the driver speaks with the
dispatcher and the conductor, and the conductor informs the passengers. The
wording is written for this game. Nothing is copied from a real recording, and
no railway's own procedure is claimed.

  radio_script.py --catalogue [--seconds FILE]   write the table and the C++ index

Roles: C dispatcher (radio), D driver (cab), T conductor (intercom),
P the same conductor on the passenger address.
"""
import argparse,csv,json,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
import voice_lines as old
KINDS=('Radio','Crossing','Animal','Quake','Wind','Ahead','Signal','Injury',
       'Gale','Rain','Lightning','Button','Dash','Stones','Vehicle','Gates') # order of Disruption::Kind
STAGES=('Order','Hold','Resume','Slow','Clear')
# Speeds must equal the caution speeds of Disruption::plan.
SPEED=dict(Radio=25,Crossing=25,Animal=25,Quake=15,Wind=45,Ahead=40,Signal=25,Injury=25,
           Gale=25,Rain=45,Lightning=25,Button=25,Dash=25,Stones=25,Vehicle=25,Gates=25)
COMMON={
 'C_Answer':'はい、こちら指令です。どうぞ。',
 'C_Call':'こちら指令です。運転士さん、応答願います。どうぞ。',
 'D_Call':'指令、こちら運転士です。どうぞ。',
 'D_Here':'はい、運転士です。どうぞ。',
 'D_Tell':'車掌さん、運転士です。いま指令と連絡が取れました。お客様へのご案内をお願いします。',
 'T_Yes':'はい、車掌です。わかりました。ご案内します。',
 'P_Resume':'お待たせいたしました。安全の確認が取れましたので、運転を再開いたします。しばらくの間、速度を落として運転します。',
 'C_Choice_Wait':'了解しました。安全の確認が取れるまで、そのままお待ちください。どうぞ。',
 'C_Choice_Slow':'了解しました。確認でき次第、徐行で先へ進んでください。どうぞ。',
 'C_Choice_Change':'了解しました。羽沢横浜国大で、東急線直通の列車に乗り換えてください。どうぞ。',
 'C_Choice_End':'了解しました。途中の駅での運転打ち切りを承認します。どうぞ。',
 'D_Ok':'了解しました。',
 'C_Clear':'こちら指令です。徐行を解除します。通常の速度で運転してください。どうぞ。',
 'D_Clear':'徐行解除、了解しました。',
}
for k,v in SPEED.items():
    if k not in ('Wind','Ahead','Rain'):COMMON['D_Go%d'%v]='時速%dキロ以下で運転再開、了解しました。'%v
    else:COMMON['D_Slow%d'%v]='時速%dキロ以下、了解しました。'%v
LINES={
 'Radio':dict(D_Order='防護無線を受信。停車します。',
  D_Report='防護無線を受信したため、停車しました。どうぞ。',
  C_Reply='了解しました。付近の安全を確認しています。指示があるまで、停車していてください。どうぞ。',
  D_Repeat='指示があるまで停車、了解しました。',
  P_Notice='お客様にお知らせいたします。ただいま、危険を知らせる信号を受信したため、停車しています。安全の確認を行っておりますので、しばらくお待ちください。',
  C_Go='こちら指令です。安全の確認が取れました。時速25キロ以下で、運転を再開してください。どうぞ。'),
 'Crossing':dict(D_Order='踏切の非常ボタン、確認。停車します。',
  D_Report='この先の踏切で、非常ボタンが押されたため、停車しました。どうぞ。',
  C_Reply='了解しました。係員が踏切を確認しています。そのままお待ちください。どうぞ。',
  D_Repeat='そのまま停車、了解しました。',
  P_Notice='お客様にお知らせいたします。この先の踏切で、非常ボタンが押されたため、停車しています。安全を確認しておりますので、しばらくお待ちください。',
  C_Go='こちら指令です。踏切に異常はありません。時速25キロ以下で、運転を再開してください。どうぞ。'),
 'Animal':dict(D_Order='線路内に動物。停車します。',
  D_Report='線路内に動物が入ったため、停車しました。これから車両を点検します。どうぞ。',
  C_Reply='了解しました。足元に注意して点検し、終わりましたら連絡してください。どうぞ。',
  D_Repeat='点検後に連絡、了解しました。',
  P_Notice='お客様にお知らせいたします。線路内に動物が入ったため、停車しています。車両の点検を行っておりますので、しばらくお待ちください。',
  C_Go='こちら指令です。車両の点検結果、異常なしと確認しました。時速25キロ以下で、運転を再開してください。どうぞ。'),
 'Quake':dict(D_Order='地震の知らせを受信。停車します。',
  D_Report='地震の知らせを受けて、停車しました。車内に、けが人の報告はありません。どうぞ。',
  C_Reply='了解しました。この区間の線路を点検しています。揺れに備えて、そのまま停車していてください。どうぞ。',
  D_Repeat='点検が終わるまで停車、了解しました。',
  P_Notice='お客様にお知らせいたします。地震の発生を知らせる信号を受けたため、停車しています。線路の点検を行っております。余震に備え、手すりや、つり革におつかまりください。',
  C_Go='こちら指令です。点検が終わりました。時速15キロ以下で、線路を確認しながら、運転を再開してください。どうぞ。'),
 'Signal':dict(D_Order='信号を確認。停車します。',
  D_Report='この先の信号機が確認できないため、停車しました。どうぞ。',
  C_Reply='了解しました。こちらで信号機の状態を確認します。指示があるまで、停車していてください。どうぞ。',
  D_Repeat='指示があるまで停車、了解しました。',
  P_Notice='お客様にお知らせいたします。信号の確認を行うため、停車しています。お急ぎのところ、ご迷惑をおかけいたします。',
  C_Go='こちら指令です。信号機の確認が取れました。次の信号機まで、時速25キロ以下で運転してください。どうぞ。'),
 'Injury':dict(C_Order='こちら指令です。前方の区間で、人身事故が発生しました。ただちに停車してください。どうぞ。',
  D_Order='前方で人身事故、了解しました。停車します。',
  D_Report='停車しました。前方の状況を教えてください。どうぞ。',
  C_Reply='了解しました。前方の区間は、運転を見合わせています。途中の駅で運転を打ち切る場合は、相談してください。どうぞ。',
  D_Repeat='前方の区間、運転見合わせ、了解しました。',
  P_Notice='お客様にお知らせいたします。この先の区間で人身事故が発生したため、停車しています。運転の再開まで、しばらくお待ちください。お急ぎのところ、ご迷惑をおかけいたします。',
  C_Go='こちら指令です。この先の駅まで、運転できるようになりました。時速25キロ以下で、運転を再開してください。どうぞ。'),
 'Gale':dict(C_Order='こちら指令です。この先の風速計が、規制値を超えました。停車してください。どうぞ。',
  D_Order='この先、風速規制、了解しました。停車します。',
  D_Report='停車しました。風が弱まるまで待機します。どうぞ。',
  C_Reply='了解しました。風速が規制値を下回るまで、運転を見合わせます。そのままお待ちください。どうぞ。',
  D_Repeat='風が弱まるまで停車、了解しました。',
  P_Notice='お客様にお知らせいたします。強い風のため、運転を見合わせています。風が弱まるまで、しばらくお待ちください。',
  C_Go='こちら指令です。風速が規制値を下回りました。時速25キロ以下で、運転を再開してください。どうぞ。'),
 'Rain':dict(C_Slow='雨量が規制値に達したため、この先の区間で速度規制を行っています。時速45キロ以下で運転してください。どうぞ。',
  P_Notice='お客様にお知らせいたします。大雨のため、この先、速度を落として運転いたします。到着が遅れる見込みです。ご迷惑をおかけいたします。'),
 'Lightning':dict(D_Order='落雷を確認。停車します。',
  D_Report='落雷があったため、停車しました。車両の機器に異常はありません。どうぞ。',
  C_Reply='了解しました。架線と信号の設備を確認しています。指示があるまで、停車していてください。どうぞ。',
  D_Repeat='指示があるまで停車、了解しました。',
  P_Notice='お客様にお知らせいたします。落雷の影響で、停車しています。電気と信号の設備を確認しておりますので、しばらくお待ちください。',
  C_Go='こちら指令です。設備に異常はありません。時速25キロ以下で、運転を再開してください。どうぞ。'),
 'Button':dict(D_Order='非常停止の合図、確認。停車します。',
  D_Report='この先の駅で、非常停止ボタンが扱われたため、停車しました。どうぞ。',
  C_Reply='了解しました。駅の係員が、ホームと線路を確認しています。そのままお待ちください。どうぞ。',
  D_Repeat='そのまま停車、了解しました。',
  P_Notice='お客様にお知らせいたします。この先の駅で、非常停止ボタンが押されたため、停車しています。安全を確認しておりますので、しばらくお待ちください。',
  C_Go='こちら指令です。ホームの安全が確認できました。時速25キロ以下で、運転を再開してください。どうぞ。'),
 'Dash':dict(D_Order='踏切を直前横断。停車します。',
  D_Report='踏切で、自動車の直前横断があったため、停車しました。接触はありません。どうぞ。',
  C_Reply='了解しました。車両と踏切の状態を確認し、終わりましたら連絡してください。どうぞ。',
  D_Repeat='確認後に連絡、了解しました。',
  P_Notice='お客様にお知らせいたします。踏切で、列車の直前を横断した自動車があったため、停車しています。安全を確認しておりますので、しばらくお待ちください。',
  C_Go='こちら指令です。車両と踏切に異常がないことを確認しました。時速25キロ以下で、運転を再開してください。どうぞ。'),
 'Stones':dict(D_Order='線路上に置き石。停車します。',
  D_Report='レールの上に石が置かれていたため、停車しました。これから線路と車両を点検します。どうぞ。',
  C_Reply='了解しました。石を取り除いて点検し、終わりましたら連絡してください。どうぞ。',
  D_Repeat='点検後に連絡、了解しました。',
  P_Notice='お客様にお知らせいたします。線路の上に石が置かれていたため、停車しています。線路と車両の点検を行っておりますので、しばらくお待ちください。',
  C_Go='こちら指令です。線路と車両の点検結果、異常なしと確認しました。時速25キロ以下で、運転を再開してください。どうぞ。'),
 'Vehicle':dict(D_Order='機器の表示灯を確認。停車します。',
  D_Report='運転台に機器の異常を示す表示が出たため、停車しました。これから点検します。どうぞ。',
  C_Reply='了解しました。機器の状態を確認し、終わりましたら連絡してください。どうぞ。',
  D_Repeat='点検後に連絡、了解しました。',
  P_Notice='お客様にお知らせいたします。車両の点検を行うため、停車しています。運転の再開まで、しばらくお待ちください。',
  C_Go='こちら指令です。車両の機器に異常がないことを確認しました。時速25キロ以下で、運転を再開してください。どうぞ。'),
 'Gates':dict(C_Order='こちら指令です。この先の駅で、ホームドアの点検を行っています。駅の手前で停車してください。どうぞ。',
  D_Order='ホームドアの点検、了解しました。停車します。',
  D_Report='駅の手前で停車しました。どうぞ。',
  C_Reply='了解しました。係員が、開かないホームドアを点検しています。そのままお待ちください。どうぞ。',
  D_Repeat='そのまま停車、了解しました。',
  P_Notice='お客様にお知らせいたします。この先の駅で、ホームドアの点検を行っているため、停車しています。しばらくお待ちください。',
  C_Go='こちら指令です。ホームドアの点検が終わりました。時速25キロ以下で、運転を再開してください。どうぞ。'),
 'Wind':dict(C_Slow='強風のため、この先の区間で速度規制を行っています。時速45キロ以下で運転してください。どうぞ。',
  P_Notice='お客様にお知らせいたします。強風のため、この先、速度を落として運転いたします。到着が遅れる見込みです。ご迷惑をおかけいたします。'),
 'Ahead':dict(C_Slow='先行列車に近づいています。間隔を取るため、時速40キロ以下で運転してください。どうぞ。',
  P_Notice='お客様にお知らせいたします。前を走る電車との間隔を調整するため、速度を落として運転いたします。'),
}
def talk():
    """(kind, stage) -> clips in order. '@' stands for the place report. A clip
    with leading dashes is spare: in a short stop '--' goes first, as a pair."""
    out={}
    for k in KINDS:
        v=SPEED[k];own=lambda n:n+'_'+k
        if 'D_Order' in LINES[k]:
            out[k,'Order']=([own('C_Order')] if 'C_Order' in LINES[k] else [])+[own('D_Order')]
            out[k,'Hold']=['D_Call','C_Answer','-@',own('D_Report'),own('C_Reply'),own('D_Repeat'),'--D_Tell','--T_Yes',own('P_Notice')]
            out[k,'Resume']=[own('C_Go'),'D_Go%d'%v]
            out[k,'Slow']=['P_Resume']
        else:out[k,'Slow']=['C_Call','D_Here',own('C_Slow'),'D_Slow%d'%v,own('P_Notice')]
        out[k,'Clear']=['C_Clear','D_Clear']
    return out
def places():
    """One place report for each next stop, shared by stations of one name."""
    rows=old.readrows(old.docs/'readings.csv')
    return {r['Auto'][len('OnceAuto_'):]:r['駅'] for r in rows},{r['Auto'][len('OnceAuto_'):]:r['読み'] for r in rows}
def bank():
    text=dict(COMMON)
    for k,own in LINES.items():text.update({n+'_'+k:t for n,t in own.items()})
    names,kana=places()
    for f in names:text['D_Where_'+f]='ただいま、%s駅の手前です。'%kana[f]
    return text
def compile_(seconds):
    text=bank();T=talk()
    used={c.lstrip('-') for row in T.values() for c in row}-{'@'}|{n for n in COMMON if n.startswith('C_Choice_')}|{'D_Ok'}
    spare={n for n in text if not n.startswith('D_Where_')}-used
    assert used<=set(text) and not spare,(used-set(text),spare)
    old.writecsv(old.docs/'radio.csv',['ファイル','役','台詞'],[['Radio_'+n,{'C':'指令','D':'運転士','T':'車掌','P':'車掌（車内放送）'}[n[0]],t] for n,t in sorted(text.items())])
    # Before the clips exist, about 7.6 characters are spoken in a second.
    rate=lambda n:seconds.get(n,round(.45+len(text[n])/7.6,2))
    where=max(rate(n) for n in text if n.startswith('D_Where_'))
    L=['// Generated by Tools/Routes/radio_script.py.','inline constexpr RadioRow radioRows[]={']
    for (k,s),row in T.items():
        cells=','.join('{"%s",%.2f,%d}'%(c.lstrip('-'),where if c.endswith('@') else rate(c.lstrip('-')),len(c)-len(c.lstrip('-'))) for c in row)
        L.append('    {%d,%d,%d,{%s}},'%(KINDS.index(k),STAGES.index(s),len(row),cells))
    L+=['};','// The same lines as captions.','inline constexpr RadioText radioTexts[]={']
    L+=['    {"%s","%s",%.2f},'%(n,t,rate(n)) for n,t in sorted(text.items()) if not n.startswith('D_Where_')]
    (old.drive/'RadioScript.inl').write_text('\n'.join(L)+'\n};\n')
    print('PASS',len(text),'clips',len(T),'exchanges, place reports',sum(n.startswith('D_Where_') for n in text))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--catalogue',action='store_true');p.add_argument('--seconds',type=Path);a=p.parse_args()
    if a.catalogue:compile_(json.loads(a.seconds.read_text()) if a.seconds else {})
