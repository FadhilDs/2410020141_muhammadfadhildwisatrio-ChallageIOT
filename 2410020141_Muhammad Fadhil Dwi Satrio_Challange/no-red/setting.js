module.exports = {
  uiPort: process.env.PORT || 1880,
  flowFile: "flow-2410020079.json",
  credentialSecret: false,
  logging: { console: { level: "info", metrics: false, audit: false } },
  telemetry: { enabled: false },
  editorTheme: { tours: false }
};