import React from 'react';
import { BrowserRouter as Router, Routes, Route } from 'react-router-dom';
import Header from './components/Header';
import Footer from './components/Footer';
import useLocalStorage from './hooks/useLocalStorage';
import Status from './components/Status';
import Settings from './components/settings/Settings';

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
