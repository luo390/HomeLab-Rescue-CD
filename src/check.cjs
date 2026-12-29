'use strict'
// Offline audit. With an optional ISO, hash the file and the artwork in a single pass.
const fs = require('node:fs')
const path = require('node:path')
const { createHash } = require('node:crypto')
const assert = require('node:assert/strict')
const disc = require('../disc.json')
const { sectorBytes, sectors, bytes, profile, artwork, physicalReadback: read } = disc
const { startLba: first, endLbaExclusive: after } = artwork
const digest = () => createHash('sha256')
const mm = n => Math.sqrt(profile.innerRadiusMm ** 2 +
  (profile.outerRadiusMm ** 2 - profile.innerRadiusMm ** 2) * n / profile.sectors)

async function check(file) {
  assert.ok(first > 0 && first < after && after <= sectors && sectors <= profile.sectors)
  assert.equal(sectors * sectorBytes, bytes)
  assert.equal(after - first, artwork.sectors)
  assert.equal(sectors - after, 16)
  assert.equal(read.bytes, bytes)
  assert.equal(read.sectorCount, sectors)
  assert.equal(read.sha256, disc.sha256)
  assert.equal(read.artworkSha256, artwork.sha256)
  const art = fs.readFileSync(path.join(__dirname, 'stars.svg'))
  assert.equal(digest().update(art).digest('hex'), artwork.svgSha256)
  for (const [index, n] of [first, after].entries())
    assert.ok(Math.abs(mm(n) - artwork.estimatedRadiiMm[index]) < 1e-8)
  console.log('SVG and record agree. Outer band: %s mm, %d sectors.',
    (mm(after) - mm(first)).toFixed(3), after - first)
  if (!file) return
  const stat = fs.statSync(file)
  assert.ok(stat.isFile() && stat.size === bytes, 'Expected a 735232000-byte ISO file')
  const full = digest(), ring = digest()
  let offset = 0
  for await (const chunk of fs.createReadStream(file)) {
    full.update(chunk)
    const start = Math.max(0, first * sectorBytes - offset)
    const end = Math.min(chunk.length, after * sectorBytes - offset)
    if (start < end) ring.update(chunk.subarray(start, end))
    offset += chunk.length
  }
  assert.equal(offset, bytes)
  assert.equal(ring.digest('hex'), artwork.sha256, 'Artwork differs')
  assert.equal(full.digest('hex'), disc.sha256, 'ISO differs')
  console.log('ISO and artwork hashes match.')
}
check(process.argv[2]).catch(error => { console.error(error.message); process.exitCode = 1 })

