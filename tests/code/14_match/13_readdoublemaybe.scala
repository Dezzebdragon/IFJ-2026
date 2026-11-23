import ifj26.*

@main def main(): Unit =
  val a: Double | Unit = readDoubleMaybe()
  val r = a match
    case d: Double => toStr(d)
    case _ => "none"
  print(r)
  print("\n")
