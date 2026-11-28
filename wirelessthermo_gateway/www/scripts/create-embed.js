const fs = require('fs');
const path = require('path');

// Get the dist directory
const distDir = path.resolve(__dirname, '../dist');

// Read the dist directory
const files = fs.readdirSync(distDir);

// Find the JS and CSS files
const jsFile = files.find(file => file.endsWith('.js'));
const cssFile = files.find(file => file.endsWith('.css'));

// Create the embed HTML
const embedHTML = `<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>WirelessThermo Gateway</title>
  <style>
${fs.readFileSync(path.join(distDir, cssFile), 'utf8')}
  </style>
</head>
<body>
  <div id="root"></div>
  <script>
${fs.readFileSync(path.join(distDir, jsFile), 'utf8')}
  </script>
</body>
</html>
`;

// Create the single-file embed
fs.writeFileSync(path.join(distDir, 'embed.html'), embedHTML);

// Create a minimalist version that can be embedded in another HTML file
const embedCode = `
<!-- Start WirelessThermo Gateway UI -->
<div id="root"></div>
<style>
${fs.readFileSync(path.join(distDir, cssFile), 'utf8')}
</style>
<script>
${fs.readFileSync(path.join(distDir, jsFile), 'utf8')}
</script>
<!-- End WirelessThermo Gateway UI -->
`;

fs.writeFileSync(path.join(distDir, 'embed-code.html'), embedCode);

console.log('Embed files created:');
console.log('- dist/embed.html: Complete standalone HTML file');
console.log('- dist/embed-code.html: HTML snippet to embed in another page');