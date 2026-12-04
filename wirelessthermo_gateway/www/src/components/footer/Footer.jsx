import React from 'react';
import './Footer.css';

const REPO_URL = 'https://github.com/supby/wirelessthermo';

function Footer({ darkMode }) {
  return (
    <footer className="footer">
      <div className="footer-content">
        <div className="footer-logo">
          <svg width="24" height="24" viewBox="0 0 24 24" fill="none" xmlns="http://www.w3.org/2000/svg">
            <path d="M12 15.5C13.933 15.5 15.5 13.933 15.5 12C15.5 10.067 13.933 8.5 12 8.5C10.067 8.5 8.5 10.067 8.5 12C8.5 13.933 10.067 15.5 12 15.5Z" stroke="currentColor" strokeWidth="1.5" strokeLinecap="round" strokeLinejoin="round"/>
            <path d="M12 4V2" stroke="currentColor" strokeWidth="1.5" strokeLinecap="round" strokeLinejoin="round"/>
            <path d="M4 12H2" stroke="currentColor" strokeWidth="1.5" strokeLinecap="round" strokeLinejoin="round"/>
            <path d="M12 20V22" stroke="currentColor" strokeWidth="1.5" strokeLinecap="round" strokeLinejoin="round"/>
            <path d="M20 12H22" stroke="currentColor" strokeWidth="1.5" strokeLinecap="round" strokeLinejoin="round"/>
          </svg>
          WirelessThermo
        </div>
        
        <p className="footer-copyright">
          © {new Date().getFullYear()} WirelessThermo Gateway
        </p>
        
        <ul className="footer-links">
          <li><a href={`${REPO_URL}/issues`} target="_blank" rel="noopener noreferrer">Help</a></li>
          <li><a href={`${REPO_URL}/tree/main/wirelessthermo_gateway#readme`} target="_blank" rel="noopener noreferrer">Documentation</a></li>
          <li><a href={REPO_URL} target="_blank" rel="noopener noreferrer">GitHub</a></li>
        </ul>
      </div>
    </footer>
  );
}

export default Footer;