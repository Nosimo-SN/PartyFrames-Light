const fs=require('node:fs'),path=require('node:path');
const {chromium}=require(process.env.PARTYLIGHT_PLAYWRIGHT||'playwright');
(async()=>{
 const root=path.resolve(__dirname,'../package/Magelight/PartyLight');
 const browser=await chromium.launch({headless:true});
 try {
  const page=await browser.newPage({viewport:{width:128,height:128},deviceScaleFactor:1});
  await page.setContent('<style>html,body{margin:0;width:128px;height:128px;background:transparent}</style>'+fs.readFileSync(path.join(root,'launcher-icon.svg'),'utf8'));
  await page.screenshot({path:path.join(root,'launcher-icon.png'),omitBackground:true});
 }finally{await browser.close();}
 console.log('Rendered 128px launcher icon.');
})().catch(error=>{console.error(error);process.exit(1);});
