"""Held-out test of the topic classifier on questions written the way students type
them (mostly word problems).  None of these sentences are used in training.

python word_test.py            -> accuracy of out/classifier.bin on this set
"""
import struct
import sys

import numpy as np

import gen
from charmap import to_bytes

TESTS = {
    'lin': [
        "i think of a number, multiply by 3 and add 4 to get 19. what is the number?",
        "a plumber charges 40 dollars plus 25 per hour. the bill was 140. how many hours did he work?",
        "the perimeter of a rectangle is 50 and the width is 10. what is the length?",
        "three consecutive integers add up to 72. what are they?",
        "sam is 4 years older than twice his sisters age. sam is 18. how old is his sister?",
        "a number decreased by 7 is 15. find the number",
    ],
    'ineq': [
        "you have 50 dollars and each ticket costs 8. how many tickets can you buy at most?",
        "a number plus 6 is less than 20. what values work?",
        "jan needs at least 300 points. she has 120 and earns 15 per game. how many games?",
        "the sum of 3x and 5 is greater than 26",
        "a van can carry at most 1200 pounds. boxes weigh 40 pounds each. how many boxes?",
        "solve 4-2x is at least 10",
    ],
    'sys': [
        "the sum of two numbers is 30 and their difference is 8. find the numbers",
        "a farm has chickens and cows with 30 heads and 74 legs. how many of each?",
        "3 apples and 2 pears cost 7 dollars, 1 apple and 4 pears cost 9 dollars. find each price",
        "a theater sold 200 tickets. adults pay 10 and kids pay 6. it made 1640 dollars. how many adult tickets?",
        "find where y=2x+1 and y=-x+7 intersect",
        "mix a 10% solution and a 30% solution to get 20 liters of 25% solution",
    ],
    'slope': [
        "a taxi costs 3 dollars plus 2 per mile. write an equation for the cost",
        "find the slope of the line through (2,3) and (6,11)",
        "a candle is 12 inches tall and burns 2 inches per hour. write a linear equation",
        "what is the rate of change from (0,5) to (4,13)",
        "write the equation of a line with slope 4 and y-intercept -2",
        "a plant grows 3 cm per week and is 5 cm tall now. write the equation",
    ],
    'expand': [
        "multiply out (x+2)(x+7)",
        "foil (2x-3)(x+5)",
        "what is (x-4) squared",
        "expand and simplify (3x+1)(x-2)",
        "distribute (x+6)(x-6)",
        "find the product of x-3 and x+8",
    ],
    'fac': [
        "factor x^2-9",
        "factorise 2x^2+7x+3 completely",
        "what are the factors of x^2+8x+15",
        "factor out the gcf from 6x^2+12x",
        "break x^2-x-20 into two binomials",
        "difference of squares 4x^2-25",
    ],
    'quad': [
        "a ball is thrown from 6 feet at 40 ft/s. when does it land?",
        "the area of a rectangle is 48 and the length is 2 more than the width. find the width",
        "find the vertex of y=x^2-6x+5",
        "use the quadratic formula on 2x^2+3x-5=0",
        "where does the parabola x^2-4x-12 cross the x axis",
        "a rocket height is h=-16t^2+64t. when does it reach the ground?",
    ],
    'expo': [
        "a car worth 20000 dollars loses 15% of its value each year. how much is it worth after 5 years?",
        "bacteria double every hour starting with 100. how many after 6 hours?",
        "you invest 1000 dollars at 5% interest compounded monthly for 10 years",
        "a radioactive sample of 80 grams has a half life of 3 days. how much remains after 12 days?",
        "solve 3^x=81",
        "what is log base 2 of 64",
    ],
    'func': [
        "if f(x)=3x-2 what is f(5)",
        "evaluate g(x)=x^2+1 at x=4",
        "find the inverse of f(x)=2x+6",
        "f(x)=x+1 and g(x)=2x, find f(g(3))",
        "a phone plan costs c(m)=0.1m+20. find c(100)",
        "evaluate f(x)=x^2-3x at x=-3",
    ],
    'pyth': [
        "a ladder 13 feet long leans against a wall with its base 5 feet away. how high up does it reach?",
        "a tv screen is 40 inches wide and 30 inches tall. how long is the diagonal?",
        "a boat sails 9 miles north then 12 miles east. how far is it from the dock?",
        "find the hypotenuse of a right triangle with legs 6 and 8",
        "is a triangle with sides 7, 24, 25 a right triangle?",
        "a kite string is 50 m long and the kite is 30 m high. how far away is the person?",
    ],
    'area': [
        "how much carpet do you need for a room 12 ft by 15 ft?",
        "find the area of a circle with diameter 10",
        "a triangular sail has base 8 m and height 12 m. what is its area?",
        "how much fencing is needed for a square yard with side 25 m?",
        "what is the circumference of a wheel with radius 14 inches",
        "a trapezoid has bases 6 and 10 and height 4. find its area",
    ],
    'vol': [
        "how much water fits in a cylindrical tank with radius 3 m and height 10 m?",
        "find the volume of a ball with radius 6 cm",
        "a box is 4 by 5 by 6. how much does it hold?",
        "an ice cream cone has radius 2 and height 9. find its volume",
        "how much wrapping paper covers a cube with edge 7?",
        "find the surface area of a sphere of radius 3",
    ],
    'dist': [
        "how far apart are the points (1,1) and (4,5)?",
        "find the midpoint between (2,8) and (6,2)",
        "a map shows towns at (0,0) and (6,8). how far apart are they?",
        "length of the segment from (-3,2) to (3,10)",
        "what point is halfway between (-4,6) and (8,0)",
        "distance from the origin to (5,12)",
    ],
    'angle': [
        "two angles of a triangle are 40 and 75 degrees. what is the third angle?",
        "what is the sum of the interior angles of a hexagon?",
        "find the complement of a 35 degree angle",
        "what is the supplement of 110 degrees",
        "each interior angle of a regular octagon measures how much?",
        "an arc in a circle of radius 6 has a central angle of 60 degrees. how long is the arc?",
    ],
    'sim': [
        "a 5 ft person casts a 3 ft shadow while a flagpole casts a 12 ft shadow. how tall is the flagpole?",
        "on a map 1 inch is 50 miles. how many miles is 3.5 inches?",
        "two similar triangles have sides 4 and 10. if the small one has a side of 6 what is the matching side?",
        "a recipe uses 3 cups of flour for 12 cookies. how many cups for 30 cookies?",
        "solve the proportion 5/8 = x/40",
        "a model car is 1/24 scale. if the model is 7 inches, how long is the real car?",
    ],
    'rtrig': [
        "a ladder makes a 70 degree angle with the ground and reaches 15 ft up the wall. how long is the ladder?",
        "from 100 m away, the angle of elevation to a building is 35 degrees. how tall is it?",
        "in a right triangle the opposite side is 5 and the hypotenuse is 13. find the angle",
        "a ramp rises 2 feet over a run of 20 feet. what angle does it make?",
        "find sin of an angle when opposite is 3 and hypotenuse is 5",
        "a plane climbs at 15 degrees for 2000 feet along its path. how high is it?",
    ],
    'unit': [
        "what is the exact value of sin 60 degrees",
        "convert 150 degrees to radians",
        "convert 3π/4 radians to degrees",
        "find cos of 225 degrees on the unit circle",
        "what is tan 45",
        "what is the sine of 300 degrees",
    ],
    'seq': [
        "a theater has 20 seats in the first row and 3 more in each row after. how many seats in row 15?",
        "find the 10th term of 3, 6, 12, 24",
        "what is the sum of the first 50 positive integers?",
        "you save 5 dollars the first week and 2 more each week. how much do you save in week 12?",
        "a ball bounces to half its height each time from 16 feet. how high on the 5th bounce?",
        "find the common difference of 7, 11, 15, 19 and the 20th term",
    ],
    'laws': [
        "two sides of a triangle are 8 and 11 with 50 degrees between them. find the third side",
        "a triangle has angles 40 and 65 degrees and the side opposite 40 is 12. find the side opposite 65",
        "find the largest angle of a triangle with sides 5, 7 and 9",
        "two ships leave port at an angle of 120 degrees and travel 30 and 40 miles. how far apart are they?",
        "find the area of a triangle with sides 6 and 9 and included angle 30 degrees",
        "use the law of sines with a=10, angle a=30, angle b=70",
    ],
    'vec': [
        "a plane flies with velocity (300,40) and the wind is (-20,15). find the resulting velocity",
        "find the magnitude of the vector (8,-6)",
        "what is the dot product of (1,2) and (3,4)",
        "find the angle between the vectors (1,0) and (1,1)",
        "a force of (3,4) newtons is doubled. what is the new force?",
        "find the unit vector in the direction of (5,12)",
    ],
    'lim': [
        "what does (x^2-1)/(x-1) approach as x goes to 1",
        "evaluate the limit of (3x^2+1)/(x^2-5) as x approaches infinity",
        "limit as x approaches 0 of (x^2+3x)/x",
        "what happens to 1/x as x gets really large",
        "find lim x→2 of (x^2-4)/(x-2)",
        "does the limit of 1/(x-3) exist at x=3",
    ],
    'deriv': [
        "how fast is the area changing: a(t)=4t^2+2t, find the rate at t=3",
        "a cars position is s(t)=t^3-6t^2. what is its velocity at t=2?",
        "find dy/dx of y=5x^3-2x",
        "what is the slope of y=x^2 at x=3",
        "differentiate sin(3x)",
        "find the instantaneous rate of change of f(x)=x^4 at x=1",
    ],
    'integ': [
        "find the area under y=x^2 from 0 to 3",
        "integrate 4x^3 dx",
        "a cars velocity is v(t)=2t. how far does it travel from t=0 to t=5?",
        "find the antiderivative of 6x^2+2",
        "evaluate the definite integral of 3x from 1 to 4",
        "water flows in at a rate of r(t)=5t. how much flows in from 0 to 2 hours",
    ],
    'tang': [
        "find the equation of the tangent line to y=x^3 at x=1",
        "write the line tangent to f(x)=x^2+2x at the point where x=-1",
        "what line touches y=2x^2 at x=2",
        "tangent to the curve x^2-3x at x=4",
        "find the linear approximation of x^3 at x=2",
        "find the tangent at x=0 for y=x^2+5x+1",
    ],
    'desc': [
        "what is the average of 85, 90, 78 and 92?",
        "find the median of 3, 9, 4, 7, 5",
        "the test scores were 70, 80, 80, 90, 100. what is the mode?",
        "what is the range of the data 12, 5, 19, 8",
        "a basketball player scored 12, 18, 9, 21 and 15 points. what was her mean score?",
        "find the mean median and mode of 2, 2, 3, 5, 8",
    ],
    'sd': [
        "find the standard deviation of 4, 8, 6, 2",
        "a test has mean 75 and standard deviation 5. what is the z-score of 85?",
        "how many standard deviations above the mean is 130 if the mean is 100 and sd is 15",
        "what percent of students scored below 60 if the mean is 70 and sd is 8",
        "find the variance and standard deviation of 10, 12, 14",
        "heights have a mean of 66 inches with sd 3. what is the z-score for 72 inches?",
    ],
    'prob': [
        "what is the probability of rolling a 6 on a die?",
        "a coin is flipped 3 times. what is the probability of 3 heads?",
        "how many ways can 5 books be arranged on a shelf?",
        "how many ways to choose 3 people from a group of 10?",
        "a bag has 5 red and 3 blue marbles. what is the probability of picking blue?",
        "if p(a)=0.3 and p(b)=0.5 are independent, find p(a and b)",
    ],
}


def load(path='out/classifier.bin'):
    blob = open(path, 'rb').read()
    nb, nt = struct.unpack('<HB', blob[4:7])
    b = np.array(struct.unpack(f'<{nt}f', blob[8:8 + 4 * nt]))
    scale = np.array(struct.unpack(f'<{nt}f', blob[8 + 4 * nt:8 + 8 * nt]))
    q = np.frombuffer(blob[8 + 8 * nt:], np.int8).reshape(nb, nt).astype(np.float64)
    return q * scale, b


def evaluate(W, b, verbose=True):
    import classify
    names = gen.TOPIC_NAMES
    hit1 = hit3 = n = 0
    per = {}
    for t, qs in TESTS.items():
        for q in qs:
            x = classify.to_matrix([classify.norm(q)])[0]
            lv = x @ W + b
            top = list(np.argsort(-lv)[:3])
            ok1 = names[top[0]] == t
            ok3 = gen.TOPIC_NAMES.index(t) in top
            hit1 += ok1
            hit3 += ok3
            n += 1
            per.setdefault(t, [0, 0])[0] += ok1
            per[t][1] += 1
            if verbose and not ok1:
                print(f"  [{t:6}] -> {names[top[0]]:6} {'(top3 ok)' if ok3 else '         '}  {q}")
    print(f"word-problem set: top-1 {hit1}/{n} ({100 * hit1 / n:.1f}%)   top-3 {hit3}/{n} ({100 * hit3 / n:.1f}%)")
    return hit1 / n, hit3 / n


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    W, b = load(sys.argv[1] if len(sys.argv) > 1 else 'out/classifier.bin')
    evaluate(W, b)
