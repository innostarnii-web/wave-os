import os,glob,shutil
S="/usr/lib/firmware"; D="usr/lib/firmware"
pats="iwlwifi-* intel/iwlwifi intel/ibt-* ath9k_htc ath10k htc_* ar5523* ar7010* ar9170* ar9271* carl9170* rtlwifi rtw88 rtw89 rtl_nic rtl_bt brcm mediatek/*MT79[26]1* mediatek/mt76* mt76* mt7601u* rt2* rt3* rt73* radeon i915 regulatory*".split()
done=set()
def add(p):
    if p in done or not os.path.lexists(p): return
    done.add(p); out=os.path.join(D,os.path.relpath(p,S))
    if os.path.islink(p):
        os.makedirs(os.path.dirname(out),exist_ok=True); os.symlink(os.readlink(p),out)
        add(os.path.normpath(os.path.join(os.path.dirname(p),os.readlink(p))))
    elif os.path.isdir(p):
        for n in os.listdir(p): add(os.path.join(p,n))
    else:
        os.makedirs(os.path.dirname(out),exist_ok=True); shutil.copy(p,out)
for pat in pats:
    for p in glob.glob(S+"/"+pat): add(p)
