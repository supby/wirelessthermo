import React from 'react';
import { BrowserRouter as Router, Routes, Route } from 'react-router-dom';
import Header from './components/header';
import Footer from './components/footer';
import useLocalStorage from './hooks/useLocalStorage';
import Status from './components/status/Status';
import Settings from './components/settings/Settings';
import './styles.css';

function App() {
  const [darkMode, setDarkMode] = useLocalStorage('darkMode', false);

  const toggleDarkMode = () => {
    setDarkMode(!darkMode);
  };

  return (
    <Router>
      <div className={`app ${darkMode ? 'dark-mode' : ''}`}>
        <div className="container">
          <Header darkMode={darkMode} toggleDarkMode={toggleDarkMode} />

          <main>
            <Routes>
              <Route path="/" element={<Status />} />
              <Route path="/status" element={<Status />} />
              <Route path="/settings" element={<Settings />} />
            </Routes>
          </main>

          <Footer darkMode={darkMode} />
        </div>
      </div>
    </Router>
  );
}

export default App;
