// Build directly from the pinned, MIT-licensed SynthKit registry.
// The GitHub Pages workflow supplies a separate checkout. No runtime CDN.
import {build} from "esbuild";
import fs from "node:fs";
import path from "node:path";
import {fileURLToPath} from "node:url";
const base = path.dirname(fileURLToPath(import.meta.url));
const [src, dest] = process.argv.slice(2).map(p => path.resolve(p));
const kit = path.join(src, "registry/synthkit");
const mods = path.join(base, "node_modules");
const result = await build({
  absWorkingDir:base, entryPoints:["panel.jsx"], bundle:true, minify:true,
  format:"esm", target:["safari16.4","chrome111","firefox115"], nodePaths:[mods],
  alias:{"@/components/synthkit":path.join(kit,"ui"), "@/lib":path.join(kit,"lib")},
  outfile:path.join(dest, "panel.js"), metafile:true,
  define:{'process.env.NODE_ENV':'"production"'}
});
const styles = ["synthkit","synthkit/case","synthkit/key","synthkit/keybed","synthkit/dial"];
fs.writeFileSync(path.join(dest,"synthkit.css"),styles.map(file=>fs.readFileSync(path.join(kit,"styles",file+".css"),"utf8")).join("\n"));
const notices = new Map([["SynthKit · https://github.com/synthkit/synthkit",fs.readFileSync(path.join(src,"LICENSE"),"utf8")]]);
for(const [name, chunk] of Object.entries(Object.values(result.metafile.outputs)[0].inputs)){
  if(!name.startsWith("node_modules/")|| !chunk.bytesInOutput)continue;
  let dir=path.dirname(path.resolve(base,name));
  while(dir.startsWith(mods)){
    const lic=fs.readdirSync(dir).find(f=>/^(licen[cs]e|copying)(\.md|\.txt)?$/i.test(f));
    if(lic){notices.set(path.relative(mods,dir),fs.readFileSync(path.join(dir,lic),"utf8"));break}
    dir=path.dirname(dir);
  }
  if(!dir.startsWith(mods)) throw Error("Missing notice for "+name);
}
fs.writeFileSync(path.join(dest,"PANEL_NOTICES.txt"),[...notices].map(([name,text])=>name+"\n\n"+text).join("\n\n"));
