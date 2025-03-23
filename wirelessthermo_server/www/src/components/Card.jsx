import React from 'react';

function Card({ title, description, count, onIncrement }) {
  return (
    <div className="card">
      <h2>{title}</h2>
      <p>{description}</p>
      <button className="counter-button" onClick={onIncrement}>
        Clicked: {count} times
      </button>
    </div>
  );
}

export default Card;