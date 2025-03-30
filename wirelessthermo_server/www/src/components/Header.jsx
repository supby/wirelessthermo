import React from 'react';
import { Link, useLocation } from 'react-router-dom';

function Header({ darkMode, toggleDarkMode }) {
  const location = useLocation();

  return (
    <header className={`header ${darkMode ? 'dark-mode' : ''}`}>
      <h1>My App</h1>
      <nav>
        <ul>
          <li>
            <Link to="/screen1" className={location.pathname === '/status' ? 'active' : ''}>
              Status
            </Link>
          </li>
          <li>
            <Link to="/screen2" className={location.pathname === '/settings' ? 'active' : ''}>
              Settings
            </Link>
          </li>
        </ul>
      </nav>
      <button onClick={toggleDarkMode}>
        {darkMode ? 'Light Mode' : 'Dark Mode'}
      </button>
    </header>
  );
}

export default Header;
