import React from 'react';

function Footer({ darkMode, onReset }) {
  return (
    <footer>
      <p>
        © {new Date().getFullYear()} Minimal React App | {' '}
        <a href="#" onClick={onReset}>Reset Counters</a>
      </p>
    </footer>
  );
}

export default Footer;