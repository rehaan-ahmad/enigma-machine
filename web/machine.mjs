export const alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
export const wheels = {
  I: ["EKMFLGDQVZNTOWYHXUSPAIBRCJ", "Q"],
  II: ["AJDKSIRUXBLHWTMCQGZNPYFVOE", "E"],
  III: ["BDFHJLCPRTXVZNYEIWGAKMUSQO", "V"],
  IV: ["ESOVPZJAYQUIRHXLNFTGKDCMWB", "J"],
  V: ["VZBRGITYUPSDNHLXAWMJQOFECK", "Z"],
};
export function defaults() {
  return {
    order: ["I", "II", "III"],
    rings: [1, 1, 1],
    start: [0, 0, 0],
    pos: [0, 0, 0],
    pairs: [],
  };
}
export function encode(machine, letter) {
  const { order, rings, pos, pairs } = machine;
  const atNotch = (i) => alphabet[pos[i]] === wheels[order[i]][1];
  if (atNotch(1)) pos[0] = (pos[0] + 1) % 26;
  if (atNotch(1) || atNotch(2)) pos[1] = (pos[1] + 1) % 26;
  pos[2] = (pos[2] + 1) % 26;
  function plug(c) {
    const pair = pairs.find((p) => p.includes(c));
    return pair ? pair[1 - pair.indexOf(c)] : c;
  }
  function pass(c, i, reverse) {
    const wiring = wheels[order[i]][0],
      shift = pos[i] - rings[i] + 1;
    const contact = (alphabet.indexOf(c) + shift + 26) % 26;
    const signal = reverse
      ? wiring.indexOf(alphabet[contact])
      : alphabet.indexOf(wiring[contact]);
    return alphabet[(signal - shift + 26) % 26];
  }
  let c = plug(letter);
  for (let i = 2; i >= 0; i--) c = pass(c, i, false);
  c = "YRUHQSLDPXNGOKMIEBFZCWVJAT"[alphabet.indexOf(c)];
  for (let i = 0; i < 3; i++) c = pass(c, i, true);
  return plug(c);
}
