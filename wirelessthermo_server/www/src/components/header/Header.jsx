import React from 'react';
import { Link, useLocation } from 'react-router-dom';
import './Header.css';

function Header({ darkMode, toggleDarkMode }) {
  const location = useLocation();

  return (
    <header className="header">
      <h1>WirelessThermo</h1>
      <nav>
        <ul>
          <li>
            <Link 
              to="/status" 
              className={location.pathname === '/status' || location.pathname === '/' ? 'active' : ''}
            >
              Status
            </Link>
          </li>
          <li>
            <Link 
              to="/settings" 
              className={location.pathname === '/settings' ? 'active' : ''}
            >
              Settings
            </Link>
          </li>
        </ul>
      </nav>
      <button 
        className="dark-mode-toggle"
        onClick={toggleDarkMode}
      >
        {darkMode ? (
          <>
            <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="currentColor">
              <path d="M12 3v1m0 16v1m9-9h-1M4 12H3m15.364 6.364l-.707-.707M6.343 6.343l-.707-.707m12.728 0l-.707.707M6.343 17.657l-.707.707M16 12a4 4 0 11-8 0 4 4 0 018 0z" />
            </svg>
            Light Mode
          </>
        ) : (
          <>
            <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="currentColor">
              <path d="M17.293 13.293A8 8 0 016.707 2.707a8.001 8.001 0 1010.586 10.586z" />
            </svg>
            Dark Mode
          </>
        )}
      </button>
    </header>
  );
}

export default Header;