const { _electron } = require('playwright-core')
const assert = require('node:assert/strict')
const path = require('node:path')

async function main() {
  const app = await _electron.launch({executablePath:require('electron'),args:[path.resolve(__dirname,'..'),'--smoke']})
  try {
    const page=await app.firstWindow()
    page.setDefaultTimeout(7000)
    const errors=[]
    page.on('pageerror',e=>errors.push(e.message))
    const field=k=>page.locator('[data-key="'+k+'"]')
    await page.locator('#connect').click()
    await field('modbus_baudrate').getByText('115200',{exact:true}).first().waitFor()
    await field('mac_auth_enabled').locator('.el-switch').click()
    await page.locator('#apply').click()
    await field('mac_auth_enabled').getByText('已验证').waitFor()
    if(process.env.N6_SCREEN) await page.screenshot({path:path.join(process.env.N6_SCREEN,'system.png')})
    await page.locator('.nav').nth(1).click()
    await field('vendor').locator('input:enabled').waitFor()
    await page.locator('input[type=file]').setInputFiles({
      name:'server.json',mimeType:'application/json',
      buffer:Buffer.from(JSON.stringify({version:1,page:'server',values:{vendor:'DEMO'}}))
    })
    await page.waitForFunction(()=>document.querySelector('[data-key=vendor] input').value==='DEMO')
    await page.locator('.nav').nth(0).click()
    await page.locator('.nav').nth(1).click()
    await field('vendor').locator('input:enabled').waitFor()
    assert.equal(await field('vendor').locator('input').inputValue(),'DEMO')
    await field('http_auth_key').locator('input').fill('HiddenABC')
    await page.locator('#apply').click()
    await page.getByRole('button',{name:'继续'}).click()
    await field('vendor').getByText('已验证').waitFor()
    assert.equal(await field('http_auth_key').locator('input').inputValue(),'')
    const frames=await page.locator('.frames').textContent()
    assert.ok(frames.includes('内容已隐藏') && !frames.includes('48 69 64 64 65 6E'))
    if(process.env.N6_SCREEN) await page.screenshot({path:path.join(process.env.N6_SCREEN,'server.png')})
    await page.locator('#connect').click()
    await page.getByText('未连接',{exact:true}).waitFor()
    assert.deepEqual(errors,[])
    console.log('PASS: Electron connect, read, write, readback, secret handling, disconnect')
  } finally { await app.close() }
}
main().catch(e=>{console.error(e);process.exitCode=1})
