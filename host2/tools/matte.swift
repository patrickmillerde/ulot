import Foundation
import Vision
import CoreImage
import AppKit
// matte ein-%04d.png aus-%04d.png anzahl : Personenmaske aus macOS Vision, 8 Bit grau
let a=CommandLine.arguments,n=Int(a[3])!,h=VNSequenceRequestHandler(),r=VNGeneratePersonSegmentationRequest();r.qualityLevel = .accurate;r.outputPixelFormat=kCVPixelFormatType_OneComponent8
let cx=CIContext(options:[.workingColorSpace:NSNull(),.outputColorSpace:NSNull()])
for i in 1...n{autoreleasepool{let u=URL(fileURLWithPath:String(format:a[1],i));let im=CIImage(contentsOf:u)!
 try! h.perform([r],on:im);let m=CIImage(cvPixelBuffer:r.results!.first!.pixelBuffer);let s=m.transformed(by:CGAffineTransform(scaleX:im.extent.width/m.extent.width,y:im.extent.height/m.extent.height))
 try! cx.writePNGRepresentation(of:s,to:URL(fileURLWithPath:String(format:a[2],i)),format:.L8,colorSpace:CGColorSpace(name:CGColorSpace.linearGray)!)}}
