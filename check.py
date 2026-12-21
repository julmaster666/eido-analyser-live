import subprocess,sys,json
expected=[]
for n in json.load(open(sys.argv[1])):
 for r in n['runs']:
  row=[r['enc'],r['start'],r['exit'],r['realTime']]
  for j,b in enumerate(r['eidolons']):
   row.extend([1 if b['result']=='capture' else 2,b['firstLimbBreakTime'],b['capshotTime'],b['capshotTime']-10,*b['limbBreakTimes']])
   st=b['shrineTime']+r['eidolons'][j-1]['end']+15000 if j else 0
   row.append(st)
   for i in range(4):
    if i<len(b['shardInsertionTimes']):st+=b['shardInsertionTimes'][i];row.append(st)
    else:row.append(0)
  expected.append(row)
for size in (17,4096,65536):
 with open(sys.argv[2],'rb') as f:actual=[list(map(int,l.split())) for l in subprocess.check_output(['/tmp/replay',str(size)],stdin=f).splitlines()]
 assert actual==expected,[(i,k,a,b) for i,(x,y) in enumerate(zip(actual,expected)) for k,(a,b) in enumerate(zip(x,y)) if a!=b]
 print(size,len(actual),sum(map(len,actual)))
