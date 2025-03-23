import React from 'react';

function Header({ darkMode, toggleDarkMode }) {
  return (
    <header>
      <h1>Minimal React App</h1>
      <button onClick={toggleDarkMode}>
        {darkMode ? 'Light Mode' : 'Dark Mode'}
      </button>
    </header>
  );
}

export default Header;