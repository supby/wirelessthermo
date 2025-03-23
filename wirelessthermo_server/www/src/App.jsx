import React, { useState, useEffect } from 'react';
import Header from './components/Header';
import Card from './components/Card';
import Footer from './components/Footer';
import useLocalStorage from './hooks/useLocalStorage';

const features = [
  { 
    title: 'Feature 1', 
    description: 'This is a sample feature card that you can edit or duplicate.' 
  },
  { 
    title: 'Feature 2', 
    description: 'Add your own content here. This React app is lightweight and fast.' 
  },
  { 
    title: 'Feature 3', 
    description: 'You can customize this template to fit your specific needs.' 
  }
];

function App() {
  const [darkMode, setDarkMode] = useLocalStorage('darkMode', false);
  const [counters, setCounters] = useLocalStorage('counters', [0, 0, 0]);

  const toggleDarkMode = () => {
    setDarkMode(!darkMode);
  };

  const incrementCounter = (index) => {
    const newCounters = [...counters];
    newCounters[index] = counters[index] + 1;
    setCounters(newCounters);
  };

  const resetCounters = (e) => {
    e.preventDefault();
    setCounters([0, 0, 0]);
  };

  return (
    <div className={`app ${darkMode ? 'dark-mode' : ''}`}>
      <div className="container">
        <Header darkMode={darkMode} toggleDarkMode={toggleDarkMode} />
        
        <main>
          <div className="card-grid">
            {features.map((feature, index) => (
              <Card 
                key={index}
                title={feature.title}
                description={feature.description}
                count={counters[index]}
                onIncrement={() => incrementCounter(index)}
              />
            ))}
          </div>
        </main>
        
        <Footer darkMode={darkMode} onReset={resetCounters} />
      </div>
    </div>
  );
}

export default App;