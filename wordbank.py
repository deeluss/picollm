"""Varied question wording for training the topic classifier (not the model).

The generator's problems use a few fixed phrasings.  Students type questions in
many other ways, so the classifier also learns from these templates.  The
held-out check (word_test.py) uses different sentences.
"""
import random

NAMES = ["ana", "ben", "carlos", "dee", "eli", "fay", "gus", "hana", "ivan", "jo", "kai", "lena", "max",
         "nia", "omar", "pia", "raj", "sara", "tom", "uma", "vic", "wes", "yara", "zoe", "she", "he"]
SHAPES = ["pentagon", "hexagon", "heptagon", "octagon", "nonagon", "decagon", "dodecagon"]
DEGS = [30, 45, 60, 90, 120, 135, 150, 210, 225, 240, 270, 300, 315, 330]
COLORS = ["red", "blue", "green", "yellow", "black", "white"]

T = {
    'lin': [
        "{name} bought {a} notebooks and a {b} dollar bag for {c} dollars total. how much was each notebook?",
        "twice a number minus {a} equals {b}. find the number",
        "{a} more than {b} times a number is {c}. what is the number?",
        "the length of a rectangle is {a} more than its width and the perimeter is {c}. find the width",
        "two consecutive even integers sum to {c}. find them",
        "{name} is {a} years older than {name2}. together their ages add to {c}. how old is {name}?",
        "a repair shop charges {a} dollars plus {b} dollars per hour. the total was {c}. how many hours?",
        "if {a} less than a number is {b}, what is the number",
        "one third of a number is {a}. find the number",
        "solve for the unknown: {a}x+{b}={c}",
        "what value of x makes {a}x-{b}={c} true",
        "a gym costs {a} to join and {b} per month. after how many months will you have paid {c}?",
        "half of a number plus {a} equals {b}",
        "the sum of a number and {a} is {b}. find it",
        "a rental costs {a} dollars a day plus a {b} dollar fee. the total is {c}. how many days?",
        "{name} has {c} stickers and gives away {a} each day. when will {name} have {b} left?",
        "find x if {a}(x-{b})={c}",
        "the product of {a} and a number, increased by {b}, is {c}",
        "a number divided by {a} is {b}",
        "the sum of three consecutive numbers is {c}",
        "an electrician charges a {a} dollar fee and {b} dollars an hour. a job cost {c}. how long was it?",
        "{a} times what number plus {b} gives {c}",
    ],
    'ineq': [
        "{name} wants to spend no more than {c} dollars. shirts cost {a} each. how many shirts can {name} buy?",
        "a number times {a} is at most {c}",
        "a number minus {a} is more than {b}",
        "you need a score of at least {c}. you have {a} points and earn {b} per round. how many rounds?",
        "an elevator holds at most {c} kg. each person is {a} kg. how many people can ride?",
        "what values of x satisfy {a}x+{b} > {c}",
        "find all numbers where twice the number is less than {c}",
        "{name} earns {a} dollars per hour and needs more than {c} dollars. how many hours must {name} work?",
        "a phone plan costs {a} plus {b} per gb and must stay under {c}. how many gb can you use?",
        "solve the inequality {a}x-{b}≤{c}",
        "how many hours can you rent a bike at {a} per hour with {c} dollars",
        "a number is no less than {a} more than {b}",
        "x plus {a} is greater than or equal to {c}",
        "the weight limit is {c} pounds. a crate weighs {a} pounds. how many crates at most?",
        "{name} must read at least {c} pages. {name} has read {a} and reads {b} a day. how many days?",
        "find the solution set of {a}-{b}x<{c}",
        "a taxi charges {a} plus {b} per mile. you have at most {c}. how far can you ride?",
    ],
    'sys': [
        "two numbers add up to {c}. one is {a} more than the other. what are they?",
        "a store sells pens for {a} and pencils for {b}. {name} bought {n} items for {c} dollars. how many pens?",
        "there are {c} animals, ducks and pigs, with {d} legs. how many ducks?",
        "{a} burgers and {b} fries cost {c}. {b} burgers and {a} fries cost {d}. how much is a burger?",
        "solve the system of equations {a}x+{b}y={c} and x-y={d}",
        "where do the lines y={a}x+{b} and y=-{c}x+{d} cross",
        "a boat goes {c} miles downstream in {a} hours and back in {b} hours. find the boat and current speed",
        "{name} has {c} coins, nickels and dimes, worth {d} cents. how many of each?",
        "{a} adults and {b} children paid {c}. {b} adults and {a} children paid {d}. find each ticket price",
        "find the intersection point of {a}x+y={b} and x+{c}y={d}",
        "a chemist mixes {a}% acid with {b}% acid to make {c} ml of {d}% acid. how much of each?",
        "the difference of two numbers is {a} and their sum is {c}",
        "solve by substitution {a}x-y={b}, x+y={c}",
        "solve by elimination: {a}x+{b}y={c}, {b}x-{a}y={d}",
        "a test has {c} questions worth {a} or {b} points for {d} points total. how many of each?",
        "two pizzas and three sodas cost {c}. one pizza and four sodas cost {d}. find the price of a soda",
        "a hotel has {c} rooms, singles and doubles, holding {d} people. how many doubles?",
    ],
    'slope': [
        "a plumber charges {a} dollars plus {b} per hour. write a linear equation for the cost",
        "write y=mx+b for the line through ({a},{b}) and ({c},{d})",
        "what is the slope between ({a},{b}) and ({c},{d})",
        "a pool has {c} gallons and drains {a} gallons per minute. write the equation",
        "find the y-intercept of the line through ({a},{b}) with slope {n}",
        "line with slope {n} passing through ({a},{b})",
        "convert {a}x+{b}y={c} to slope intercept form",
        "a car rental is {a} per day plus {b}. model the cost with a linear function",
        "what is the slope and y intercept of {a}x-{b}y={c}",
        "point slope form through ({a},{b}) with m={n}",
        "rise over run between ({a},{b}) and ({c},{d})",
        "a tree is {a} feet tall and grows {b} feet per year. write an equation for its height",
        "find the equation of the line containing ({a},{b}) and ({c},{d})",
        "a savings account starts at {c} and you add {a} every week. write the linear model",
        "how steep is the line from ({a},{b}) to ({c},{d})",
        "rewrite {a}x+y={c} as y=mx+b",
    ],
    'expand': [
        "simplify (x+{a})(x-{b})", "multiply the binomials (x+{a}) and (x+{b})", "square the binomial (x+{a})",
        "({a}x+{b}) squared", "use foil on (x-{a})(x+{b})", "write (x+{a})^2 in standard form",
        "expand the product (x+{a})(x+{b})", "remove the brackets (x-{a})(x-{b})",
        "multiply ({k}x-1)({n}x+2)", "find (x+{a}) times (x-{b})", "what is (x-{a})(x-{a})",
        "multiply out the brackets ({k}x+{a})(x-{b})", "expand ({k}x-{a})^2",
    ],
    'fac': [
        "factor the trinomial x^2+{a}x+{b}", "write x^2-{a}x+{b} as a product", "factor completely {k}x^2-{b}",
        "find two binomials whose product is x^2+{a}x+{b}", "factor by grouping {k}x^2+{b}x+{c}",
        "pull out the greatest common factor of {a}x^2+{b}x", "can x^2+{a}x+{b} be factored",
        "factor the difference of two squares x^2-{a}", "factor the perfect square x^2+{a}x+{b}",
        "factorize x^2 - {a}", "what times what gives x^2+{a}x+{b}", "factor {k}x^2-{a}x-{b}",
    ],
    'quad': [
        "solve x^2+{a}x-{b}=0", "find the roots of {k}x^2-{b}x+{c}=0", "find the zeros of x^2-{a}x+{b}",
        "a rock is dropped from {c} feet: h=-16t^2+{c}. when does it hit the ground",
        "a ball is kicked up at {a} ft/s from {b} feet. how long until it lands?",
        "the product of two consecutive integers is {c}. find them",
        "a garden has area {c} and its length is {a} more than its width. find the dimensions",
        "find the vertex and axis of symmetry of y={k}x^2+{b}x+{c}",
        "what is the maximum height of h=-16t^2+{a}t+{b}",
        "complete the square for x^2+{a}x+{b}=0",
        "how many solutions does x^2+{a}x+{b}=0 have? use the discriminant",
        "where does y=x^2-{a} cross the x-axis", "solve by factoring x^2-{a}x+{b}=0",
        "the x-intercepts of the parabola y=x^2+{a}x-{b}", "solve {k}x^2={a}x+{b}",
        "a projectile follows h=-5t^2+{a}t+{b}. when does it land",
        "find the minimum of y=x^2-{a}x+{b}",
    ],
    'expo': [
        "a population of {c} grows by {p}% each year. what is it after {n} years",
        "a car loses {p}% of its value every year. it cost {c}. what is it worth after {n} years",
        "{c} dollars is invested at {p}% compounded annually. how much after {n} years",
        "an investment of {c} earns {p}% interest compounded continuously for {n} years",
        "a substance has a half life of {n} hours. start with {c} grams. how much is left after {a} hours",
        "cells triple every day. start with {a}. how many after {n} days",
        "solve {k}^x={c}", "simplify x^{a}*x^{b}", "use exponent rules on (x^{a})^{b}", "evaluate log({c})",
        "find ln({a})", "solve log base {k} of x = {n}", "how long until {c} dollars doubles at {p}% interest",
        "the value of a laptop depreciates {p}% a year from {c}. value after {n} years",
        "a colony of {a} ants doubles every week. how many after {n} weeks",
        "{p}% interest compounded quarterly on {c} dollars for {n} years",
        "simplify x^{a}/x^{b}", "what power of {k} gives {c}",
    ],
    'func': [
        "if f(x)={a}x+{b}, find f({c})", "given g(x)=x^2-{a}, evaluate g({b})",
        "find h({a}) when h(x)={b}x-{c}", "for f(x)=x+{a} and g(x)={b}x find f(g({c}))",
        "what is the inverse function of f(x)={a}x-{b}", "find f^-1 when f(x)={a}x+{b}",
        "plug x={a} into f(x)={b}x^2+{c}", "the cost of n items is c(n)={a}n+{b}. find c({c})",
        "f(x)={a}x-{b}. what is f of {c}", "find the output of y={a}x+{b} when the input is {c}",
        "evaluate the composition g(f({a})) with f(x)=x-{b} and g(x)={c}x",
        "the function p(t)={a}t+{b} gives the price. what is p({c})",
        "undo the function f(x)={a}x+{b}", "what is f(-{a}) if f(x)=x^2+{b}",
    ],
    'pyth': [
        "a {c} ft ladder reaches {a} ft up a wall. how far is its base from the wall",
        "a rectangle is {a} by {b}. how long is its diagonal",
        "{name} walks {a} blocks east and {b} blocks north. how far is that in a straight line",
        "the legs of a right triangle are {a} and {b}. find the hypotenuse",
        "a right triangle has hypotenuse {c} and one leg {a}. find the other leg",
        "do the sides {a}, {b}, {c} form a right triangle",
        "a baseball diamond is a square with side 90 ft. how far is it from home to second base",
        "a wire from the top of a {a} m pole is anchored {b} m from its base. how long is the wire",
        "how long is the diagonal of a {a} inch by {b} inch screen",
        "use a^2+b^2=c^2 with a={a} and b={b}",
        "a ramp covers {a} ft horizontally and rises {b} ft. how long is the ramp",
        "corner to corner distance across a square field with side {a}",
        "a plane flies {a} km west then {b} km south. how far is it from the start",
        "the screen diagonal is {c} inches and the width is {a}. find the height",
    ],
    'area': [
        "find the area of a rectangle {a} by {b}", "what is the perimeter of a square with sides of {a}",
        "how much paint covers a wall {a} m by {b} m", "the area of a triangle with base {a} and height {b}",
        "a circular pool has radius {a} ft. find its area", "how far around a circular track with diameter {a}",
        "area of a parallelogram with base {a} and height {b}",
        "a trapezoid has parallel sides {a} and {b} and height {c}. area?",
        "how many square feet of tile for a floor {a} ft by {b} ft", "fencing around a field {a} m by {b} m",
        "the circumference of a circle with radius {a}", "a pizza has a diameter of {a} inches. what is its area",
        "grass seed for a lawn {a} by {b} yards", "the border of a square photo with side {a} cm",
        "how much space does a circular rug of radius {a} cover",
    ],
    'vol': [
        "volume of a cylinder with radius {a} and height {b}",
        "how much air is inside a basketball with radius {a} inches",
        "volume of a rectangular prism {a} by {b} by {c}",
        "a cone shaped cup has radius {a} and height {b}. how much does it hold",
        "surface area of a cube with side {a}", "how much paint covers a sphere of radius {a}",
        "a fish tank is {a} cm long, {b} cm wide and {c} cm tall. find its volume",
        "a square pyramid has base side {a} and height {b}. find the volume",
        "how many cubic feet of soil fill a box {a} by {b} by {c} ft",
        "a soup can has radius {a} cm and height {b} cm. find its capacity",
        "a silo is a cylinder with radius {a} m and height {b} m. how much grain fits",
        "the surface area of a cylinder with radius {a} and height {b}",
        "how much does a cubic box with edge {a} hold",
    ],
    'dist': [
        "find the distance between ({a},{b}) and ({c},{d})",
        "how long is the segment joining ({a},{b}) and ({c},{d})",
        "the midpoint of the segment from ({a},{b}) to ({c},{d})",
        "two cities are at ({a},{b}) and ({c},{d}) on a grid. find the distance between them",
        "the center of a circle whose diameter goes from ({a},{b}) to ({c},{d})",
        "how far is ({a},{b}) from the origin", "the point halfway between ({a},{b}) and ({c},{d})",
        "use the distance formula on ({a},{b}) and ({c},{d})",
        "a bird flies from ({a},{b}) to ({c},{d}). how far did it fly",
        "distance and midpoint of ({a},{b}) and ({c},{d})",
    ],
    'angle': [
        "two angles of a triangle measure {a} and {b}. find the missing angle",
        "find the sum of the interior angles of a polygon with {n} sides",
        "each exterior angle of a regular {shape}", "what angle is supplementary to {a} degrees",
        "what angle is complementary to {a}", "the angles of a triangle are x, {a} and {b}. find x",
        "how many degrees are in each angle of a regular {shape}",
        "arc length for radius {a} and central angle {b} degrees",
        "two angles form a straight line. one is {a} degrees. find the other",
        "two angles form a right angle. one is {a}. find the other", "interior angle sum of a {shape}",
        "the third angle of a triangle with angles {a} and {b}",
    ],
    'sim': [
        "a tree casts a {a} m shadow while a {b} m pole casts a {c} m shadow. how tall is the tree",
        "solve the proportion {a}/{b}=x/{c}", "on a blueprint 1 cm is {a} m. a room is {b} cm. real size?",
        "if {a} gallons cost {b} dollars how much do {c} gallons cost",
        "similar triangles with scale factor {k}: a side of {b} matches what",
        "a photo {a} by {b} is enlarged to a width of {c}. what is the new height",
        "{a} workers build {b} chairs. at the same rate how many chairs do {c} workers build",
        "a map scale is 1 cm : {c} km. two towns are {a} cm apart on the map. real distance?",
        "x/{a} = {b}/{c}", "find the missing side of similar triangles with sides {a}, {b} and {c}, x",
        "a car goes {a} miles on {b} gallons. how far on {c} gallons",
        "{a} is to {b} as x is to {c}",
    ],
    'rtrig': [
        "a ladder leaning at {d1} degrees reaches {b} ft up. how long is the ladder",
        "the angle of elevation to the top of a tree is {d1} degrees from {b} m away. how tall is the tree",
        "the angle of depression from a {b} m cliff to a boat is {d1} degrees. how far is the boat",
        "find the missing side using sine: angle {d1}, hypotenuse {b}",
        "use tangent to find the opposite side with angle {d1} and adjacent {b}",
        "a kite on a {c} ft string makes a {d1} degree angle with the ground. how high is it",
        "a ramp rises {a} in over {c} in. find the angle of the ramp",
        "soh cah toa with opposite {a} and adjacent {b}. find the angle",
        "find the angle whose cosine is {a} over {c}",
        "a right triangle has an angle of {d1} and opposite side {b}. find the hypotenuse",
        "a guy wire makes a {d1} degree angle with the ground and reaches {b} m up a pole. wire length?",
        "cos of an angle is adjacent {a} over hypotenuse {c}. find the angle",
    ],
    'unit': [
        "exact value of cos({deg})", "what is sin {deg} degrees", "convert {deg} degrees to radians",
        "change {k}π/{n} radians into degrees", "evaluate tan({deg})", "the reference angle and sin of {deg}",
        "on the unit circle what is the x coordinate at {deg} degrees", "the y value on the unit circle at {deg}",
        "radian measure of {deg} degrees", "cos of {deg} degrees exactly", "sin({deg}) without a calculator",
        "how many degrees is π/{n}",
    ],
    'seq': [
        "find term {n} of the arithmetic sequence {s}", "the sum of the first {n} terms of {s}",
        "the first term is {a} and the common difference is {b}. find term {n}",
        "a geometric sequence starts at {a} with ratio {k}. find the {n}th term",
        "an auditorium has {a} seats in row 1 and {b} more in each row. how many in row {n}",
        "a ball is dropped from {c} ft and bounces back to half its height. height of bounce {n}",
        "{name} runs {a} miles the first week and adds {b} each week. how far in week {n}",
        "a salary of {c} goes up {a} each year. what is it in year {n}",
        "what is the common ratio of {s}", "next term in the pattern {s}",
        "a stack of cans has {a} on the bottom row and one fewer each row above. how many rows",
        "nth term formula for {s}", "find the {n}th term of {s}",
    ],
    'laws': [
        "in triangle abc, a={a}, b={b}, angle c={deg}. find side c",
        "use the law of cosines with sides {a} and {b} and included angle {d1}",
        "use the law of sines: angle a={d1}, angle b={d2}, side a={a}",
        "find angle c when the sides are {a}, {b} and {c}",
        "two hikers walk {a} km and {b} km with {d1} degrees between their paths. how far apart are they",
        "a triangular lot has sides {a} and {b} meeting at {d1} degrees. find its area",
        "area of a triangle with sides {a} and {b} and the angle {d1} between them",
        "a surveyor measures angles of {d1} and {d2} and a side of {a}. find the other side",
        "an oblique triangle has sides {a}, {b}, {c}. find its angles",
        "sas triangle with sides {a} and {b} and angle {d1}. third side?",
    ],
    'vec': [
        "add the vectors ({a},{b}) and ({c},{d})", "subtract ({a},{b}) minus ({c},{d})",
        "the length of the vector ({a},{b})", "dot product of u=({a},{b}) and v=({c},{d})",
        "the angle between u=({a},{b}) and v=({c},{d})", "multiply the vector ({a},{b}) by {n}",
        "a boat heads ({a},{b}) and the current pushes ({c},{d}). find the resultant",
        "normalize the vector ({a},{b})", "forces ({a},{b}) and ({c},{d}) act on a box. find the net force",
        "are ({a},{b}) and ({c},{d}) perpendicular", "magnitude and direction of ({a},{b})",
        "scalar multiple {n} times ({a},{b})",
    ],
    'lim': [
        "evaluate the limit as x approaches {a} of (x^2-{a2})/(x-{a})",
        "what value does (x^2-{a2})/(x-{a}) approach near x={a}",
        "find the limit at infinity of ({a}x^2+{b})/({c}x^2-{d})", "lim x to {a} of {b}x+{c}",
        "find the horizontal asymptote of ({a}x+{b})/({c}x-{d})", "the limit of (x^2+{a}x)/x as x goes to 0",
        "does the limit of 1/(x-{a}) exist as x approaches {a}", "end behavior of ({a}x^3)/({b}x^2)",
        "use direct substitution to find the limit of x^2+{a} at x={b}",
        "find the limit by factoring (x^2-{a2})/(x+{a})", "what does {a}/x approach as x grows",
    ],
    'deriv': [
        "find the derivative of {poly}", "differentiate y={poly}", "what is f'(x) for f(x)={poly}",
        "find dy/dx if y={poly}", "a particle is at s(t)={polyt}. find its velocity at t={n}",
        "how fast is f changing at x={n} if f(x)={poly}", "slope of the curve y={poly} at x={n}",
        "use the power rule on {poly}", "the derivative of cos({a}x)", "derivative of e^({a}x)",
        "use the chain rule on ({a}x+{b})^{n}", "marginal cost if c(x)={poly}",
        "when is the derivative of {poly} equal to zero", "instantaneous velocity of s(t)={polyt} at t={n}",
    ],
    'integ': [
        "find the integral of {poly}", "integrate {poly} dx", "area under the curve {poly} from {a} to {b}",
        "evaluate the definite integral of {poly} from {a} to {b}", "antiderivative of {poly}",
        "velocity is v(t)={polyt}. find the distance traveled from t={a} to t={b}",
        "find the total change if the rate is {poly} from {a} to {b}", "indefinite integral of {poly}",
        "reverse power rule on {poly}", "accumulated amount from {a} to {b} of {poly}",
        "find f(x) if f'(x)={poly}",
    ],
    'tang': [
        "find the tangent line to {poly} at x={n}", "equation of the line tangent to y={poly} at x={n}",
        "the tangent to the graph of f(x)={poly} where x={n}", "the line that just touches {poly} at x={n}",
        "write the tangent line equation at x={n} for y={poly}", "linearization of {poly} at x={n}",
        "slope and equation of the tangent at x={n} for {poly}", "tangent line of {poly} at the point x={n}",
    ],
    'desc': [
        "find the mean of {list}", "what is the median of {list}", "find the mode of {list}",
        "the range of {list}", "average of the numbers {list}", "{name}s quiz scores are {list}. find the average",
        "the heights of plants are {list}. what is the median height",
        "daily temperatures were {list}. find the mean and range", "measures of center for {list}",
        "the ages of the players are {list}. what is the most common age",
        "mean median mode and range of {list}", "summarize the data {list}",
    ],
    'sd': [
        "find the standard deviation of {list}", "sample standard deviation of {list}",
        "population standard deviation of {list}", "calculate the variance of {list}",
        "the mean is {m} and the standard deviation is {sd}. z score of {x}?",
        "a score of {x} on a test with mean {m} and sd {sd}. how unusual is it",
        "z-score for x={x} if the mean is {m} and sigma is {sd}",
        "what percent falls below {x} with mean {m} and standard deviation {sd}",
        "how spread out is the data {list}", "normal probability below {x} for mean {m}, sd {sd}",
        "standardize {x} with mean {m} and standard deviation {sd}",
    ],
    'prob': [
        "a jar has {a} red and {b} green candies. chance of picking green?",
        "how many ways can {n} people line up", "how many committees of {k} from {n} people",
        "a spinner has {n} equal parts. chance of landing on 1", "flip a coin {k} times. chance of all heads",
        "roll two dice. chance the sum is {k}", "how many ways to arrange the letters of a {n} letter word",
        "find {n} choose {k}", "permutations of {n} things taken {k} at a time", "{n} factorial",
        "events a and b are independent with p(a)={pa} and p(b)={pb}. find p(a or b)",
        "binomial probability with n={n}, p={pa}, k={k}", "draw two cards without replacement. both aces?",
        "odds of drawing a {color} marble from {a} {color} and {b} others",
        "the chance of rain is {p}% each day. chance it rains two days in a row",
    ],
}


def _poly(R, v='x'):
    terms = []
    for p in sorted(R.sample(range(0, 5), R.randint(1, 3)), reverse=True):
        c = R.randint(1, 9) * R.choice([1, -1])
        s = ('-' if c < 0 else '+') + (str(abs(c)) if abs(c) != 1 or p == 0 else '')
        s += '' if p == 0 else v if p == 1 else f"{v}^{p}"
        terms.append(s)
    out = ''.join(terms)
    return out[1:] if out[0] == '+' else out


def fill(t, R):
    a, b, c, d = (R.randint(2, 60) for _ in range(4))
    start, step = R.randint(-10, 20), R.randint(-6, 9) or 2
    seq = ', '.join(str(start + i * step) for i in range(R.randint(3, 4)))
    if R.random() < 0.4:
        r = R.choice([2, 3, -2])
        seq = ', '.join(str(start * r ** i or 1) for i in range(3))
    vals = {
        'a': a, 'b': b, 'c': c, 'd': d, 'n': R.randint(2, 15), 'k': R.randint(2, 6),
        'p': R.choice([2, 3, 4, 5, 6, 8, 10, 12, 15, 20, 25]), 'deg': R.choice(DEGS),
        'd1': R.randint(15, 80), 'd2': R.randint(15, 80), 'name': R.choice(NAMES), 'name2': R.choice(NAMES),
        'shape': R.choice(SHAPES), 'color': R.choice(COLORS), 'a2': a * a,
        'list': ', '.join(str(R.randint(0, 99)) for _ in range(R.randint(4, 8))), 's': seq,
        'poly': _poly(R), 'polyt': _poly(R, 't'), 'x': R.randint(40, 120), 'm': R.randint(40, 100),
        'sd': R.randint(3, 20), 'pa': round(R.uniform(0.1, 0.9), 1), 'pb': round(R.uniform(0.1, 0.9), 1),
    }
    out = t.format(**vals)
    if R.random() < 0.3:   # some people skip the punctuation, some add "please"
        out = out.replace('?', '').replace('.', ' ')
    if R.random() < 0.1:
        out = R.choice(["please ", "help: ", "q: ", "how do i "]) + out
    return ' '.join(out.split())


def sample(topic, R):
    return fill(R.choice(T[topic]), R)


if __name__ == '__main__':
    import sys
    sys.stdout.reconfigure(encoding='utf-8')
    R = random.Random(1)
    for t in T:
        print(t, '|', sample(t, R))
