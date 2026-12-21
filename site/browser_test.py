from playwright.sync_api import sync_playwright
import subprocess, time, urllib.request, shutil
url="http://127.0.0.1:3097"
server=subprocess.Popen(['node','site/server.mjs'])
try:
 def send(i):
  row=[1000,1000,0,1100,1150,18324,35560,52760,0,0,100860,1,0,0,0,0,0]+[0]*28
  data='H'+'a'*32+':'+str(i)+':'+(','.join(map(str,row))+';')*i
  return urllib.request.urlopen(urllib.request.Request(url+'/api/live-v1',data.encode(),{'Content-Type':'application/x-eido-live'})).read().decode()
 with sync_playwright() as p:
  browser=p.chromium.launch(executable_path=shutil.which('chromium'))
  key=send(1)
  page=browser.new_page(viewport={'width':390,'height':844})
  errors=[];page.on('pageerror',lambda e: errors.append(str(e)))
  page.goto(url+'/live');page.fill('#key',key);page.click('#join')
  page.wait_for_selector('article')
  assert '−0.012' in page.inner_text('article')
  assert page.evaluate('document.body.scrollWidth <= innerWidth')
  page.context.set_offline(True)
  page.wait_for_function("document.querySelector('output').textContent.includes('perdue')")
  send(2);send(3);page.context.set_offline(False)
  page.wait_for_function("document.querySelectorAll('#runs option').length===4")
  page.click('#lang');page.select_option('#method','48099')
  assert '0.001' in page.inner_text('article')
  with page.expect_download() as dl:page.click('#save')
  assert dl.value.suggested_filename=='eido-live.json'
  page.click('#stop');assert page.locator('article').count()==0
  assert not errors,errors
  print('Chromium OK')
  browser.close()
finally:
 server.terminate();server.wait()
