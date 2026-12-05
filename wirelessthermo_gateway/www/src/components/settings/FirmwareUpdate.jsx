import React, { useState, useEffect, useRef } from 'react';

// Firmware update over WiFi: uploads a .bin to POST /api/update.
// The gateway writes it to its spare flash slot, restarts into it, and keeps
// it only if it runs 2 minutes and connects to WiFi; otherwise it goes back
// to the previous version on its own.
function FirmwareUpdate() {
  const [status, setStatus] = useState(null);
  const [file, setFile] = useState(null);
  const [password, setPassword] = useState('');
  const [phase, setPhase] = useState('idle'); // idle | uploading | restarting | trial | done | error
  const [progress, setProgress] = useState(0);
  const [message, setMessage] = useState('');
  const pollRef = useRef(null);

  const loadStatus = async () => {
    try {
      const r = await fetch('/api/status');
      if (r.ok) {
        const s = await r.json();
        setStatus(s);
        return s;
      }
    } catch (e) {
      // gateway not reachable (restarting)
    }
    return null;
  };

  useEffect(() => {
    loadStatus();
    return () => clearInterval(pollRef.current);
  }, []);

  // After the upload: wait for the gateway to come back, then follow the
  // trial. A kept update runs from the other flash slot; after a rollback
  // the gateway is back on the slot it started from.
  const waitForRestart = (oldSlot) => {
    const started = Date.now();
    clearInterval(pollRef.current);
    pollRef.current = setInterval(async () => {
      const s = await loadStatus();
      const elapsed = Math.round((Date.now() - started) / 1000);
      if (!s || !s.ota) {
        setMessage(`Gateway is restarting... (${elapsed}s)`);
        if (elapsed > 300) {
          clearInterval(pollRef.current);
          setPhase('error');
          setMessage('The gateway has not come back after 5 minutes. Check it, or reload this page later.');
        }
        return;
      }
      if (s.uptimeSeconds > elapsed + 10) {
        return;  // still the old run: the restart hasn't happened yet
      }
      if (s.ota.pendingVerify) {
        setPhase('trial');
        setMessage(`Running ${s.firmwareVersion} on trial (${s.uptimeSeconds}s). It is kept after 2 minutes with WiFi connected.`);
        return;
      }
      clearInterval(pollRef.current);
      if (s.ota.partition === oldSlot) {
        setPhase('error');
        setMessage(`The new firmware did not pass its checks and was rolled back: running ${s.firmwareVersion} again.`);
      } else {
        setPhase('done');
        setMessage(`Update complete: firmware ${s.firmwareVersion} is installed and verified.`);
      }
    }, 3000);
  };

  const onUpload = () => {
    if (!file) return;
    setPhase('uploading');
    setProgress(0);
    setMessage('');
    const oldSlot = status && status.ota ? status.ota.partition : null;

    const form = new FormData();
    form.append('firmware', file, file.name);

    const xhr = new XMLHttpRequest();
    xhr.open('POST', '/api/update');
    xhr.setRequestHeader('X-Update-Password', password);
    xhr.upload.onprogress = (e) => {
      if (e.lengthComputable) setProgress(Math.round((e.loaded / e.total) * 100));
    };
    xhr.onload = () => {
      let body = {};
      try { body = JSON.parse(xhr.responseText); } catch (e) { /* not JSON */ }
      if (xhr.status === 200) {
        setPhase('restarting');
        setMessage('Firmware uploaded and verified. Gateway is restarting...');
        setPassword('');
        waitForRestart(oldSlot);
      } else {
        setPhase('error');
        setMessage(body.message || `Upload failed (HTTP ${xhr.status})`);
      }
    };
    xhr.onerror = () => {
      setPhase('error');
      setMessage('Upload failed: connection lost.');
    };
    xhr.send(form);
  };

  const busy = phase === 'uploading' || phase === 'restarting' || phase === 'trial';
  const passwordSet = status && status.ota && status.ota.updatePasswordSet;

  return (
    <div className="form-section firmware-update">
      <h3>Firmware update</h3>
      {status && (
        <p className="firmware-current">
          Installed: <strong>{status.firmwareVersion}</strong>
          {status.ota && <> (slot {status.ota.partition}{status.ota.pendingVerify ? ', on trial' : ''})</>}
          {status.model && <><br />{status.model}</>}
        </p>
      )}
      {status && !passwordSet && (
        <div className="error-message">Set a firmware update password above (and save) before updating.</div>
      )}
      <div className="form-group">
        <label htmlFor="firmwareFile">Firmware file (.bin):</label>
        <input type="file" id="firmwareFile" accept=".bin,application/octet-stream"
          onChange={(e) => setFile(e.target.files[0] || null)} className="form-control" disabled={busy} />
      </div>
      <div className="form-group">
        <label htmlFor="firmwarePassword">Update password:</label>
        <input type="password" id="firmwarePassword" value={password} autoComplete="current-password"
          onChange={(e) => setPassword(e.target.value)} className="form-control" disabled={busy} />
      </div>
      {phase === 'uploading' && (
        <div className="upload-progress">
          <div className="upload-progress-bar" style={{ width: `${progress}%` }} />
          <span>{progress}%</span>
        </div>
      )}
      {message && (
        <div className={phase === 'error' ? 'error-message' : 'success-message'}>{message}</div>
      )}
      <button type="button" onClick={onUpload} disabled={!file || !password || busy || !passwordSet}>
        {phase === 'uploading' ? 'Uploading...' : 'Upload and install'}
      </button>
      <p className="form-hint">
        Use <code>.pio/build/&lt;board&gt;/firmware.bin</code>. Boiler control pauses for about 30 s while the
        gateway restarts. If the new firmware does not run properly, the previous version comes back by itself.
      </p>
    </div>
  );
}

export default FirmwareUpdate;
