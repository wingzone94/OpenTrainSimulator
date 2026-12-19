// Pinned authoring tool, kept outside the project. Parse only verified station symbols.
const fs = require('node:fs')
const path = require('node:path')
const {Resvg} = require(require.resolve('@resvg/resvg-js',{paths:[path.resolve(process.argv[2])]}))
const src = fs.readFileSync(process.argv[3],'utf8')
if (!src.includes('<svg') || /<!ENTITY|<script|<image|<foreignObject|(?:href|src)\s*=\s*['"](?!#)|url\((?!#)/i.test(src)) {
    throw new Error('Unsupported external resource in station symbol')
}
const body = new Resvg(src,{fitTo:{mode:'width',value:512},font:{loadSystemFonts:false}}).render()
if (body.width!==512 || body.height!==512) throw new Error('Station symbol must be square')
fs.writeFileSync(process.argv[4],body.asPng())
