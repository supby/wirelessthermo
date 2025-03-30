import React from 'react';

function Footer({ darkMode }) {
  return (
    <footer>
      <p>
        © {new Date().getFullYear()} Minimal React App | {' '}
      </p>
    </footer>
  );
}

export default Footer;