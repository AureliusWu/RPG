"""Deterministic mechanical cues for the Returning Bells campaign.
Run independently from the original sound bank. No source recordings required.
"""
from synthesize import time, metal, rumble, crack, save, noise, env, put, bubbles, swell, np

def sound_bank():
    for name,hz,low in [('ebb',174,87), ('flood',292,105)]:
        t = time(2.8)
        bell = metal(t, hz, 1.5, True) + .56 * rumble(t, low, .74)
        surf = noise(t, 230, 3200) * swell(t,.79,.19,.52)
        bell += .19 * surf
        bubbles(bell, .52, .67, 16, .12)
        save(name, bell, .38)
    t = time(.85)
    chain = np.zeros_like(t)
    for i,at in enumerate((0.,.078,.16,.26,.32,.44,.51)):
        put(chain, at, metal(t, 748-37*i, .067) + .32 * crack(t), .38 + .063*i)
    save('drag', chain, .19)
    t = time(1.45)
    save('reeve', rumble(t,88,.18) + metal(t,215,.34) + .42 * crack(t), .25)
    t = time(.54)
    save('pawl', .31 * crack(t) + .28 * metal(t, 679, .082) + rumble(t,175,.061), .17)
    t = time(1.46)
    breath = noise(t, 720, 2600) * swell(t,.44,.2,.27)
    save('glass', .19 * breath + metal(t,595,.61,True)[::-1] * .39 + metal(t,394,.78,True), .35)
    t = time(1.42)
    surge = noise(t, 44, 680) * env(t,.23,.4)
    save('peal', .36 * surge + metal(t,110,.7,True) + rumble(t,75,.34), .43)
    t = time(.48)
    save('fan', noise(t,400,4700)*swell(t,.085,.042,.106) + .63*crack(t) + metal(t,1030,.06), .1)
    t = time(.72)
    save('lance', metal(t,438,.17) + rumble(t,138,.085) + .22*noise(t,900,5800)*swell(t,.08,.04,.11), .18)

if __name__ == '__main__':
    sound_bank()
